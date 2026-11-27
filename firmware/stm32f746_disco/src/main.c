#include "FIR_coeff.h"
#include "system_config.h"
#include "arm_math.h"
#include "FIR_filter.h"
#include "IIR_filter.h"
#include "stm32f7_wm8994_init.h"
#include "main.h"
#include "notes.h"
#include "arm_math.h"
#include "tickTimer.h"
#include "signalTables.h"

#pragma GCC optimize ("O0")


#define SAMPLE_RATE 44100.0

static void usbUserProcess(USBH_HandleTypeDef *pHost, uint8_t vId);
static void midiApplication();

USBH_HandleTypeDef hUSBHost;
static uint8_t midiReceiveBuffer[MIDI_BUF_SIZE];
static __IO uint32_t USBReceiveAvailable = 0;
static AppState appState = APP_IDLE;


extern int16_t rx_sample_L;
extern int16_t rx_sample_R;
extern int16_t tx_sample_L;
extern int16_t tx_sample_R;

static uint16_t potValue=1; // Valeur du potentiomètre
float Fwave;
float Fwave1=440;
int etat=0;

arm_iir_instance_f32 ARM_IIR_F32;
float32_t state_f32[10];
float32_t coeffs_f32[9];




//============================================================================




typedef struct {
    float attack;
    float decay;
    float sustain;
    float release;
    float currentLevel;
    float increment;
    uint8_t state;
} ADSR_t;

ADSR_t adsr = {0.1f, 0.1f, 0.8f, 0.5f, 0.0f, 0.0f, 0};


void ADSR_update(ADSR_t *adsr) {
    switch (adsr->state) {
        case 1:
            adsr->currentLevel += adsr->increment;
            if (adsr->currentLevel >= 1.0f) {
                adsr->currentLevel = 1.0f;
                adsr->state = 2;
                adsr->increment = (adsr->sustain - 1.0f) / (adsr->decay * SAMPLE_RATE);
            }
            break;
        case 2:
            adsr->currentLevel += adsr->increment;
            if (adsr->currentLevel <= adsr->sustain) {
                adsr->currentLevel = adsr->sustain;
                adsr->state = 3;
            }
            break;
        case 3:

            break;
        case 4:
            adsr->currentLevel += adsr->increment;
            if (adsr->currentLevel <= 0.0f) {
                adsr->currentLevel = 0.0f;
                adsr->state = 0;
            }
            break;
    }
}

//============================================================================

void BSP_AUDIO_SAI_Interrupt_CallBack() {
    static float theta = 0;
    float32_t y_L = 0;
    float32_t y_R = 0;

    theta += (2.0 * Fwave / SAMPLE_RATE);

    if (theta >= 1.0) {
        theta -= 1.0;
    }


    y_L = 2.0 * theta - 1.0;
    y_R = y_L;


    ADSR_update(&adsr);


    y_L *= adsr.currentLevel;
    y_R = y_L;


    float32_t x_sample_f = y_L;
    float32_t y_sample_f = 0;

    BSP_LED_On(LED1);


    if (etat) {
        float32_t fc = (float32_t)potValue * Fwave1;
        IIR_calc_coeff_f32(&ARM_IIR_F32, 2, fc, SAMPLE_RATE);
        etat = 0;
    }

    IIR_filt_f32(&ARM_IIR_F32, &x_sample_f, &y_sample_f);

    tx_sample_L = (int16_t)(y_sample_f * 32767);
    tx_sample_R = tx_sample_L;

    BSP_LED_Off(LED1);
}


//============================================================================
//		INTERRUPTION CALLBACK ON TIMER PERIOD
//============================================================================
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
	if (htim->Instance==TIM5)
	{

	}
}
//============================================================================
int main(void)
{
	  HAL_Init();
	  MPU_Config();         // configure the MPU attributes as write-through
	  CPU_CACHE_Enable();   // enable the CPU cache
	  SystemClock_Config(); // configure the system clock to 200 Mhz

	  BSP_LED_Init(LED1);   // initialise LED on GPIO pin P   (also accessible on arduino header)
	  BSP_GPIO_Init();      // initialise diagnostic GPIO pin P   (accessible on arduino header)
	  BSP_PB_Init(BUTTON_KEY, BUTTON_MODE_GPIO); // configure the  blue user pushbutton in GPIO mode
	  BSP_SDRAM_Init();

	  USBH_Init(&hUSBHost, usbUserProcess, 0);
	  USBH_RegisterClass(&hUSBHost, USBH_MIDI_CLASS);
	  USBH_Start(&hUSBHost);

	  HAL_Delay(200);

	 // tickTimerInit(1);
	  IIR_init_f32(&ARM_IIR_F32, N_FILTER, coeffs_f32, state_f32,1);


	  stm32f7_wm8994_init(AUDIO_FREQUENCY_44K,
						  IO_METHOD_INTR,
						  INPUT_DEVICE_INPUT_LINE_1,
						  OUTPUT_DEVICE_HEADPHONE,
						  WM8994_HP_OUT_ANALOG_GAIN_0DB,
						  WM8994_LINE_IN_GAIN_0DB,
						  WM8994_DMIC_GAIN_9DB,
						  0,
						  0);



  while(1)
  {
			midiApplication();
			USBH_Process(&hUSBHost);
  }
}
//=================================================================
void usbUserProcess(USBH_HandleTypeDef *usbHost, uint8_t eventID) {
	UNUSED(usbHost);
	switch (eventID) {
	case HOST_USER_SELECT_CONFIGURATION:
		break;
	case HOST_USER_DISCONNECTION:
		appState = APP_DISCONNECT;
		BSP_LED_Off(LED_GREEN);
		break;
	case HOST_USER_CLASS_ACTIVE:
		appState = APP_READY;
		BSP_LED_On(LED_GREEN);
		break;
	case HOST_USER_CONNECTION:
		appState = APP_START;
		break;
	default:
		break;
	}
}
//=================================================================
void midiApplication(void)
{
	switch (appState) {
	case APP_READY:
		USBH_MIDI_Receive(&hUSBHost, midiReceiveBuffer, MIDI_BUF_SIZE);
		appState = APP_RUNNING;
		break;
	case APP_RUNNING:
		if (USBReceiveAvailable) {
			USBReceiveAvailable = 0;
			USBH_MIDI_Receive(&hUSBHost, midiReceiveBuffer, MIDI_BUF_SIZE);
		}
		break;
	case APP_DISCONNECT:
		appState = APP_IDLE;
		USBH_MIDI_Stop(&hUSBHost);
		break;
	default:
		break;
	}
}
//=================================================================

int tab_midi_log[100];

void processMidiPackets() {
    static int i = 0;

    uint8_t *ptr = midiReceiveBuffer;
    uint16_t numPackets = USBH_MIDI_GetLastReceivedDataSize(&hUSBHost) / 4;

    if (numPackets != 0) {
        while (numPackets--) {
            ptr++;
            uint32_t type = *ptr++;
            uint32_t subtype = *ptr++;
            uint32_t vel = *ptr++;

            tab_midi_log[i] = type;
            i = (i + 1) % 100;
            tab_midi_log[i] = subtype;
            i = (i + 1) % 100;
            tab_midi_log[i] = vel;
            i = (i + 1) % 100;

            type = type & 0xF0;
            switch (type) {
                case 0x90:
                    Fwave = table_freq[subtype];
                    Fwave1 = table_freq[subtype];
                    etat = 1;

                    adsr.state = 1;
                    adsr.increment = 1.0f / (adsr.attack * SAMPLE_RATE);
                    break;
                case 0x80:
                    Fwave = 0.0;

                    adsr.state = 4;
                    adsr.increment = -adsr.currentLevel / (adsr.release * SAMPLE_RATE);
                    break;
                case 0xb0:
                    potValue = vel;
                    break;
                default:
                    break;
            }
        }
    }
}



//=================================================================
void USBH_MIDI_ReceiveCallback(USBH_HandleTypeDef *phost) {
		processMidiPackets();
	USBReceiveAvailable = 1;
}
//=================================================================

