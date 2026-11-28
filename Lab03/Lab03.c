#include "tsani.h"
#include <ansi_c.h>
#include <cvirte.h>
#include <userint.h>
#include "toolbox.h"
#include "d:\TSANI\WORK\Vysotsky\Lab03.h"

static int panelHandle;

#define DAC_ADDRESS     2
#define DAC_CTRL_REG    0x00
#define DAC_DATA_REG    0x02
#define ADC_DATA_REG    0x16  
#define ADC_CTRL_REG	0x10
#define ADC_CMD_REG 	0x11


// TODO: вынести из мэйна измерение АЦП, ЦАП, написать все возможные обработки ошибок. Такая вот херня.



void Avalon_Write(int address, int subaddress, int data) {
    unsigned int full_addr = ((unsigned int)(subaddress & 0x1FFF) << 3) | (address & 0x07);
    portMask(0, 0xff); 
	portMask(1, 0xff);

    portOut(0, (unsigned char)(full_addr & 0xff));
    portOut(1, (unsigned char)((full_addr >> 8) & 0xff));
    portOut(2, 0x07); 
	Delay(0.000004); 
	portOut(2, 0x06); 

    portOut(0, (unsigned char)(data & 0xff));
    portOut(1, (unsigned char)((data >> 8) & 0xff));
    portOut(2, 0x02); 
	Delay(0.000004); 
	portOut(2, 0x06);
}


int Avalon_Read(int address, int subaddress) {
    unsigned int full_addr = ((unsigned int)(subaddress & 0x1FFF) << 3) | (address & 0x07);
    unsigned int data;

    portMask(0, 0xff); portMask(1, 0xff);
    portOut(0, (unsigned char)(full_addr & 0xff));
    portOut(1, (unsigned char)((full_addr >> 8) & 0xff));
    portOut(2, 0x07); Delay(0.000004); portOut(2, 0x06); 
    portMask(0, 0x00); portMask(1, 0x00); 
    portOut(2, 0x04); Delay(0.000006);    

    unsigned char p0, p1;
    portIn(0, &p0); portIn(1, &p1);
    data = ((unsigned int)p0) | (((unsigned int)p1) << 8);

    portOut(2, 0x06); 
    portMask(0, 0xff); portMask(1, 0xff);

    return data & 0xFFFF;
}


int main (int argc, char *argv[]) {
    int error = 0;
	int i;
	double val;
	double dacin[256];
	double dacout[256];
	double adcin[1024];
	int adcout[1024];

    nullChk (InitCVIRTE (0, argv, 0));
    errChk (panelHandle = LoadPanel (0, "Lab03.uir", PANEL));

    ni6251Slot(2);
    portMask(2, 0x07); 
	portOut(2, 0x06);

    printf("DAC measure\n");
    Avalon_Write(DAC_ADDRESS, DAC_CTRL_REG, 0x03);
    Delay(0.01);

    
    for(i = 0; i < 256; i++) {
        dacin[i] = (double)i;
        Avalon_Write(DAC_ADDRESS, DAC_DATA_REG, i);
        Delay(0.002); 
        analogIn(1, &val); 

  		dacout[i] = val;
		printf("val = %f\n", val);
    }

    //DAC_ID = PANEL_DAC;
    //SetAxisScalingMode(panelHandle, PANEL_DAC, VAL_LEFT_YAXIS, VAL_MANUAL, 0, 3.3);
    //SetAxisScalingMode(panelHandle, PANEL_DAC, VAL_BOTTOM_XAXIS, VAL_MANUAL, 0, 256);
    //PlotXY(panelHandle, PANEL_DAC, dacin, dacout, 256, VAL_DOUBLE, VAL_DOUBLE, VAL_THIN_LINE, VAL_EMPTY_SQUARE, VAL_SOLID, 1, VAL_RED);

	DeleteGraphPlot(panelHandle, PANEL_DAC, -1, VAL_IMMEDIATE_DRAW);
	PlotY(panelHandle, PANEL_DAC, dacout, 256, VAL_DOUBLE, VAL_THIN_LINE, VAL_EMPTY_SQUARE, VAL_SOLID, 1, VAL_GREEN);
	//PlotXY(panelHandle, PANEL_DAC, dacin, dacout, 256, VAL_DOUBLE, VAL_DOUBLE, VAL_THIN_LINE, VAL_EMPTY_SQUARE, VAL_SOLID, 1, VAL_RED);
    
    //SetCtrlVal(panelHandle, PANEL_ZERO_DAC, min_dac);
    //SetCtrlVal(panelHandle, PANEL_SCALE_DAC, max_dac - 3.3);
    
    //flag = 1;
	
	printf("ADC measure\n");
	Avalon_Write(DAC_ADDRESS, ADC_CTRL_REG, 0x05);
	Avalon_Write(DAC_ADDRESS, 0x12, 0);
	Avalon_Write(DAC_ADDRESS, 0x13, 0);
	Avalon_Write(DAC_ADDRESS, 0x14, 0);
	
	
    for(i = 0; i < 1024; i++) {
        val = ((double)i) / 1024.0 * 2.56;
		adcin[i] = val;
		
        analogOut(1, val); 
        Delay(0.001); 

		Avalon_Write(DAC_ADDRESS, ADC_CMD_REG, 0x03);
     	Delay(0.001);
		
		adcout[i] = Avalon_Read(DAC_ADDRESS, ADC_DATA_REG) & 0x3FF;
		if (i%100 == 0) {
			printf("Step %d, %f, %d\n", i, val, adcout[i]);
		}
	}
	
    //SetAxisScalingMode(panelHandle, PANEL_ADC, VAL_LEFT_YAXIS, VAL_MANUAL, 0, 1024);
    //SetAxisScalingMode(panelHandle, PANEL_ADC, VAL_BOTTOM_XAXIS, VAL_MANUAL, 0, 2.56);
    //PlotXY(panelHandle, PANEL_ADC, adcin, adcout, 1024, VAL_DOUBLE, VAL_INTEGER, VAL_THIN_LINE, VAL_EMPTY_SQUARE, VAL_SOLID, 1, VAL_RED);
	DeleteGraphPlot(panelHandle, PANEL_ADC, -1, VAL_IMMEDIATE_DRAW);
	//PlotY(panelHandle, PANEL_ADC,   adcout,     1024,       VAL_INTEGER, VAL_THIN_LINE, VAL_EMPTY_SQUARE, VAL_SOLID, 1,  VAL_GREEN);
	PlotXY(panelHandle, PANEL_ADC, adcin, adcout, 1024, VAL_DOUBLE, VAL_INTEGER, VAL_THIN_LINE, VAL_EMPTY_SQUARE, VAL_SOLID, 1, VAL_RED);                   
   
    //SetCtrlVal(panelHandle, PANEL_ZERO_ADC, min_adc);
    //SetCtrlVal(panelHandle, PANEL_SCALE_ADC, max_adc - 2.56);
	
    errChk (DisplayPanel (panelHandle));
    errChk (RunUserInterface ());

Error:
    ni6251Close();
    DiscardPanel (panelHandle);
    return 0;
}

int CVICALLBACK panelCB (int panel, int event, void *callbackData, int eventData1, int eventData2) {
    if (event == EVENT_CLOSE) QuitUserInterface (0);
    return 0;
}
