/**************************************************************************/
/* LabWindows/CVI User Interface Resource (UIR) Include File              */
/* Copyright (c) National Instruments 2026. All Rights Reserved.          */
/*                                                                        */
/* WARNING: Do not add to, delete from, or otherwise modify the contents  */
/*          of this include file.                                         */
/**************************************************************************/

#include <userint.h>

#ifdef __cplusplus
    extern "C" {
#endif

     /* Panels and Controls: */

#define  PANEL                            1
#define  PANEL_SIGNAL_SHAPE               2
#define  PANEL_AMPLITUDE                  3
#define  PANEL_FREQUENCY                  4
#define  PANEL_SAMPLE_RATE                5
#define  PANEL_NUM_POINTS                 6
#define  PANEL_FOURIER                    7
#define  PANEL_GRAPH                      8
#define  PANEL_STOP_BTN                   9       /* callback function: StopBtnCB */
#define  PANEL_START_BTN                  10      /* callback function: StartBtnCB */
#define  PANEL_TIMER                      11      /* callback function: TimerCB */
#define  PANEL_F_MIN                      12
#define  PANEL_F_MAX                      13
#define  PANEL_F_STEPS                    14
#define  PANEL_STEP_DUR                   15
#define  PANEL_SWEEP_BTN                  16      /* callback function: SweepBtnCB */


     /* Menu Bars, Menus, and Menu Items: */

          /* (no menu bars in the resource file) */


     /* Callback Prototypes: */

int  CVICALLBACK StartBtnCB(int panel, int control, int event, void *callbackData, int eventData1, int eventData2);
int  CVICALLBACK StopBtnCB(int panel, int control, int event, void *callbackData, int eventData1, int eventData2);
int  CVICALLBACK SweepBtnCB(int panel, int control, int event, void *callbackData, int eventData1, int eventData2);
int  CVICALLBACK TimerCB(int panel, int control, int event, void *callbackData, int eventData1, int eventData2);


#ifdef __cplusplus
    }
#endif
