/*
 * MTR Tiny MD : commande d'un moteur brushless (RP2040, DRV8316R, AS5600L).
 *
 * NON TESTÉ SUR CARTE : la lecture du capteur à l'adresse 0x40, le refus de
 * démarrer et la coupure en marche ont été compilés et testés sur ordinateur
 * seulement.
 *
 * Alimentation : 9 V au maximum sur la révision 1.2.2. Au-delà d'environ 12 V,
 * le transistor d'entrée Q1 dépasse sa limite. Le firmware ne peut pas mesurer
 * cette tension. Voir Docs/protection-entree-Q1.md.
 */
#include <Arduino.h>
#include <SimpleFOC.h>
#include <Wire.h>
#include <SPI.h>
#include <SimpleFOCDrivers.h>
#include "drivers/drv8316/drv8316.h"
#include <Adafruit_NeoPixel.h>
#include "Tiny_MD_Params.h"
#include "hardware/watchdog.h"
#include "tmd_safety.h"

#define TARGET_RP2040
#define SIMPLEFOC_DRV8316

// Prototype for the function
void printDRV8316Status();

// NeoPixel
Adafruit_NeoPixel pixels(NUMPIXELS, WS2812B_PIN, NEO_GRB + NEO_KHZ800);

// The board carries an AS5600L: same registers as the AS5600, but default I2C
// address 0x40 instead of 0x36. SimpleFOC's AS5048_I2C also uses 0x40, but with
// other registers: do not use it here.
MagneticSensorI2CConfig_s as5600lConfig()
{
	MagneticSensorI2CConfig_s config = AS5600_I2C;
	config.chip_address = TMD_AS5600L_ADDRESS;
	return config;
}

// magnetic sensor instance - MagneticSensorI2C
MagneticSensorI2C sensor = MagneticSensorI2C(as5600lConfig());

// Decides whether the motor may run (pure module, see tmd_safety.h)
tmd_guard_t guard;
bool motorStarted = false;
unsigned long lastStatusRead = 0;
unsigned long lastFaultReport = 0;

// The I2C driver of this core waits forever if the bus is stuck, which would
// freeze the last PWM values. The watchdog then resets the board; the DRV8316
// inputs have pull-downs, so the outputs switch off.
const uint32_t WATCHDOG_START_MS = 8000;
const uint32_t WATCHDOG_RUN_MS = 1000;
const unsigned long STATUS_PERIOD_MS = 100;
const uint8_t START_READS_MAX = 20;

// BLDC motor & driver instance
BLDCMotor motor = BLDCMotor(13);
DRV8316Driver6PWM driver = DRV8316Driver6PWM(DRV8316_INH_A, DRV8316_INL_A, DRV8316_INH_B, DRV8316_INL_B, DRV8316_INH_C, DRV8316_INL_C, DRV8316_SPI_CS, false, DRV8316_DRV_OFF, DRV8316_nFAULT);

// velocity set point variable
float target_velocity = 0;

// instantiate the commander
Commander command = Commander(Serial);
void doTarget(char *cmd) { command.scalar(&target_velocity, cmd); }

// Power stage off: DRVOFF high turns the six MOSFETs off, nSLEEP low puts the
// DRV8316 to sleep.
void powerStageOff()
{
	pinMode(DRV8316_DRV_OFF, OUTPUT);
	digitalWrite(DRV8316_DRV_OFF, HIGH);
	pinMode(DRV8316_nSLEEP, OUTPUT);
	digitalWrite(DRV8316_nSLEEP, LOW);
}

void stopMotor()
{
	if (motorStarted)
		motor.disable();
	motorStarted = false;
	powerStageOff();
}

// Reads the AS5600L STATUS register. Returns false if the sensor does not answer.
bool readSensorStatus(uint8_t *status)
{
	Wire.beginTransmission((uint8_t)TMD_AS5600L_ADDRESS);
	Wire.write((uint8_t)TMD_AS5600L_REG_STATUS);
	if (Wire.endTransmission(false) != 0)
		return false;
	if (Wire.requestFrom((uint8_t)TMD_AS5600L_ADDRESS, (size_t)1) != 1)
		return false;
	int value = Wire.read();
	if (value < 0)
		return false;
	*status = (uint8_t)value;
	return true;
}

// Motor refused or stopped: stays off until reset, and says why.
void reportFault()
{
	if (lastFaultReport != 0 && millis() - lastFaultReport < 2000)
		return;
	lastFaultReport = millis();
	pixels.setPixelColor(0, pixels.Color(60, 0, 0));
	pixels.show();
	Serial.print(F("MOTOR OFF: "));
	Serial.println(tmd_state_text(guard.state));
}

void setup()
{
	powerStageOff();
	tmd_guard_init(&guard);
	watchdog_enable(WATCHDOG_START_MS, true);

	Serial.begin(115200);
	pixels.begin(); // INITIALIZE NeoPixel strip object (REQUIRED)
	delay(1000);

	// The motor is not powered until the sensor has answered
	tmd_guard_supply(&guard, SUPPLY_VOLTAGE);
	Wire.begin();
	for (uint8_t i = 0; i < START_READS_MAX && !tmd_guard_motor_allowed(&guard); i++)
	{
		uint8_t status = 0;
		bool answered = readSensorStatus(&status);
		tmd_guard_start_read(&guard, answered, status);
		delay(10);
	}
	tmd_guard_start_end(&guard);
	if (!tmd_guard_motor_allowed(&guard))
	{
		reportFault();
		return;
	}

	// Wake the DRV8316 up; its outputs stay off until motor.init()
	digitalWrite(DRV8316_nSLEEP, HIGH);
	delay(1000);

	// initialise magnetic sensor hardware
	sensor.init();
	// link the motor to the sensor
	motor.linkSensor(&sensor);

	// driver config
	// power supply voltage [V], see Tiny_MD_Params.h
	driver.voltage_power_supply = SUPPLY_VOLTAGE;
	driver.init();
	// link the motor and the driver
	motor.linkDriver(&driver);

	// set motion control loop to be used
	motor.controller = MotionControlType::velocity;

	// contoller configuration
	// default parameters in defaults.h

	// velocity PI controller parameters
	motor.PID_velocity.P = 0.2f;
	motor.PID_velocity.I = 20;
	motor.PID_velocity.D = 0;
	// default voltage_power_supply
	motor.voltage_limit = 6;
	// jerk control using voltage voltage ramp
	// default value is 300 volts per sec  ~ 0.3V per millisecond
	motor.PID_velocity.output_ramp = 1000;

	// velocity low pass filtering
	// default 5ms - try different values to see what is the best.
	// the lower the less filtered
	motor.LPF_velocity.Tf = 0.01f;

	// comment out if not needed
	motor.useMonitoring(Serial);

	// initialize motor, then align sensor and start FOC
	watchdog_update();
	motorStarted = true;
	if (!motor.init() || !motor.initFOC())
	{
		tmd_guard_motor_init_failed(&guard);
		stopMotor();
		reportFault();
		return;
	}

	// add target command T
	command.add('T', doTarget, "target velocity");

	Serial.println(F("Motor ready."));
	Serial.println(F("Set the target velocity using serial terminal:"));

	printDRV8316Status();
	watchdog_enable(WATCHDOG_RUN_MS, true);
}

void loop()
{
	watchdog_update();
	if (!tmd_guard_motor_allowed(&guard))
	{
		reportFault();
		return;
	}

	Red		= random(0, 255);
	Green	= random(0, 255);
	Blue	= random(0, 255);
	pixels.clear(); // Set all pixel colors to 'off'
	pixels.setPixelColor(0, pixels.Color(Red, Green, Blue));
 	pixels.show();   // Send the updated pixel colors to the hardware.

	// Sensor update
	sensor.update();

	Serial.print((sensor.getMechanicalAngle()*180/PI));
	Serial.print(",");
	Serial.print((sensor.getVelocity()*180/PI));
	Serial.print(",");
	Serial.print((sensor.getFullRotations()));
	Serial.print(",");
	Serial.print((motor.shaft_angle*180/PI));
	Serial.print(",");
	Serial.println((motor.shaft_velocity*180/PI));

	// main FOC algorithm function
	motor.loopFOC();

	// Sensor lost while running: the angle is no longer valid, stop the motor
	tmd_guard_run_angle(&guard, sensor.currWireError == 0);
	if (millis() - lastStatusRead >= STATUS_PERIOD_MS)
	{
		lastStatusRead = millis();
		uint8_t status = 0;
		bool answered = readSensorStatus(&status);
		tmd_guard_run_status(&guard, answered, status);
	}
	if (!tmd_guard_motor_allowed(&guard))
	{
		stopMotor();
		return;
	}

	// Motion control function
	motor.move(target_velocity);

	// function intended to be used with serial plotter to monitor motor variables
	//motor.monitor();

	// user communication
	command.run();
	
	//delay(500);

}

void printDRV8316Status()
{
	DRV8316Status status = driver.getStatus();
	Serial.println("DRV8316 Status:");
	Serial.print("Fault: ");
	Serial.println(status.isFault());
	Serial.print("Buck Error: ");
	Serial.print(status.isBuckError());
	Serial.print("  Undervoltage: ");
	Serial.print(status.isBuckUnderVoltage());
	Serial.print("  OverCurrent: ");
	Serial.println(status.isBuckOverCurrent());
	Serial.print("Charge Pump UnderVoltage: ");
	Serial.println(status.isChargePumpUnderVoltage());
	Serial.print("OTP Error: ");
	Serial.println(status.isOneTimeProgrammingError());
	Serial.print("OverCurrent: ");
	Serial.print(status.isOverCurrent());
	Serial.print("  Ah: ");
	Serial.print(status.isOverCurrent_Ah());
	Serial.print("  Al: ");
	Serial.print(status.isOverCurrent_Al());
	Serial.print("  Bh: ");
	Serial.print(status.isOverCurrent_Bh());
	Serial.print("  Bl: ");
	Serial.print(status.isOverCurrent_Bl());
	Serial.print("  Ch: ");
	Serial.print(status.isOverCurrent_Ch());
	Serial.print("  Cl: ");
	Serial.println(status.isOverCurrent_Cl());
	Serial.print("OverTemperature: ");
	Serial.print(status.isOverTemperature());
	Serial.print("  Shutdown: ");
	Serial.print(status.isOverTemperatureShutdown());
	Serial.print("  Warning: ");
	Serial.println(status.isOverTemperatureWarning());
	Serial.print("OverVoltage: ");
	Serial.println(status.isOverVoltage());
	Serial.print("PowerOnReset: ");
	Serial.println(status.isPowerOnReset());
	Serial.print("SPI Error: ");
	Serial.print(status.isSPIError());
	Serial.print("  Address: ");
	Serial.print(status.isSPIAddressError());
	Serial.print("  Clock: ");
	Serial.print(status.isSPIClockFramingError());
	Serial.print("  Parity: ");
	Serial.println(status.isSPIParityError());
	if (status.isFault())
		driver.clearFault();
	delayMicroseconds(1); // ensure 400ns delay
	DRV8316_PWMMode val = driver.getPWMMode();
	Serial.print("PWM Mode: ");
	Serial.println(val);
	delayMicroseconds(1); // ensure 400ns delay
	bool lock = driver.isRegistersLocked();
	Serial.print("Lock: ");
	Serial.println(lock);
}
