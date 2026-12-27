#define WS2812B_PIN         25
#define NUMPIXELS           1 

#define DRV8316_INL_A       14
#define DRV8316_INH_A       15
#define DRV8316_INL_B       12
#define DRV8316_INH_B       13
#define DRV8316_INL_C       10
#define DRV8316_INH_C       11
#define DRV8316_nFAULT      7
#define DRV8316_nSLEEP      6
#define DRV8316_DRV_OFF     8
#define DRV8316_SPI_CS      17


#define DRV8316_CSENSE_A    26
#define DRV8316_CSENSE_B    27
#define DRV8316_CSENSE_C    28
#define DRV8316_VREF_ADC    29

// Supply voltage declared to SimpleFOC [V]. Must match the real supply.
// 9 V maximum on board revision 1.2.2: Q1 (AO3401A) sees the whole input voltage
// between gate and source, 12 V absolute maximum. See Docs/protection-entree-Q1.md.
// The firmware refuses to start the motor above TMD_SUPPLY_MAX_V (tmd_safety.h).
#define SUPPLY_VOLTAGE      9.0f

int Red = 0;
int Green = 0;
int Blue = 0;




