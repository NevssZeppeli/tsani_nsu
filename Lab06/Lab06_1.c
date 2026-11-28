#include <analysis.h>
#include "tsani.h"
#include <ansi_c.h>
#include <cvirte.h>
#include <userint.h>
#include "toolbox.h"
#include "Lab_06_1.h"

static int panelHandle;
static int g_IsRunning = 0; // флаг о состо€нии работы
static int g_PointNum = 1000; // количество точек по умолчанию
static double *g_Waveform = NULL; // данные осциллографа 
static int g_DevicesOpened = 0;	
static double *g_Spectrum = NULL; // модуль спектра
static double *g_Freqs = NULL; // частоты по OX




int InitDevices() {
	char status_fgen, status_scope;
	// int fgen_slot = 6;
	// int scope_slot = 7;
	
	/*
	“о ли € криворук, то ли мен€ скамит библиотека.
	ѕо методичке, да и по смыслу при проверке порта должно возвращатьс€ VI_TRUE/VI_FALSE,
	однако эта др€нь возращает нуль. » вроде бы оборудование даже работает.
	 то-то точно не прав, но кто - неведомо. ¬ажно: на моей установке, слоты 6 и 7. ¬аши могут быть другими.
	“акие дела. »спользуем на страх и риск.
	*/
	
	
	status_fgen = fgenSlot(6);
	//printf("%d\n", status_fgen);
	status_scope = scopeSlot(7);
	//printf("%d\n", status_scope);
	
	//printf("%d\n", status_fgen);
	//printf("%d\n", status_scope);	
	// проверка слотов
	//if (status_fgen != 0) {
	//	MessagePopup("OOPS", "status_fgen false");
	//	return -1;
	//} 
	

	//if (status_scope != 0){
	//	MessagePopup("OOPS", "status_scope false");
	//	return -1;
	//}
	if (g_Waveform == NULL) {
		g_Waveform = (double*)malloc(g_PointNum * sizeof(double));
	}
	g_DevicesOpened = 1;
	return 0;
}

void StartGeneration() {
	double freq = 1000.0;
	double ampl = 1.0;
	int shape = 0;
	
	GetCtrlVal(panelHandle, PANEL_FREQUENCY, &freq);
	GetCtrlVal(panelHandle, PANEL_AMPLITUDE, &ampl);
	GetCtrlVal(panelHandle, PANEL_SIGNAL_SHAPE, &shape);
	
	int fgen_shape = (shape == 0) ? FGEN_SINE : FGEN_SQUARE;
	
	fgenStartStandartWaveForm(ampl, freq, fgen_shape);
	
	
	g_IsRunning = 1;
}

void StopGeneration() {
	if (g_IsRunning) {
		fgenStop();
		g_IsRunning = 0;
	}
}
	
void calcFFT(double *signal, int numSamples, double sample_rate) {
	double *real = NULL;
	double *im = NULL;
	double mean = 0.0;
	
	
	real = (double*)malloc(numSamples * sizeof(double));
	im = (double*)malloc(numSamples * sizeof(double));
	
	if (g_Spectrum == NULL) g_Spectrum = (double*)malloc((numSamples/2) * sizeof(double)); 
	else g_Spectrum = (double*)realloc(g_Spectrum, (numSamples/2) * sizeof(double)); 
	
	if (g_Freqs == NULL) g_Freqs = (double*)malloc((numSamples/2) * sizeof(double)); 
	else g_Freqs = (double*)realloc(g_Freqs, (numSamples/2) * sizeof(double));
	
	for (int i = 0; i < numSamples; i++) mean += signal[i];
	mean /= numSamples;
	
	for (int i = 0; i < numSamples; i++) {
		real[i] = signal[i] - mean;
		im[i] = 0.0;
	}
	
	FFT(real, im, numSamples);
	
	for (int i = 0; i < numSamples /2; i++) {
		double mod = sqrt(real[i]*real[i] + im[i]*im[i]);
		g_Spectrum[i] = mod * 2.0/numSamples;
		g_Freqs[i] = i * (sample_rate/numSamples);
	
	}
	
	/*
	for (int k = 0; k < 10; k++) {
		printf("Freq[%d] = %f, Ampl[%d] = %f\n", k, g_Freqs[k], k, g_Spectrum[k]);
	}
	*/
	
	
	SetAxisScalingMode(panelHandle, PANEL_FOURIER, VAL_BOTTOM_XAXIS, VAL_MANUAL, 0, sample_rate/2.0); // попробовать логарифмическую шкалу -- совет преподавател€

	//SetCtrlAttribute(panelHandle, PANEL_FOURIER, ATTR_YMAP_MODE, VAL_AUTOSCALE);
	
	
	DeleteGraphPlot(panelHandle, PANEL_FOURIER, -1, VAL_IMMEDIATE_DRAW);
	PlotXY(panelHandle, PANEL_FOURIER, 
		g_Freqs, g_Spectrum, numSamples/2, 
		VAL_DOUBLE, VAL_DOUBLE,
		VAL_CONNECTED_POINTS, 
		VAL_SOLID_SQUARE, 
		VAL_SOLID, 1, 
		VAL_CYAN);
	
	free(real);
	free(im);
}

void ReadPlotWaveForm() {
	if (!g_IsRunning) return;
	
	double sample_rate = 100000.0;
	int nread = 0;
	
	GetCtrlVal(panelHandle, PANEL_SAMPLE_RATE, &sample_rate);
	GetCtrlVal(panelHandle, PANEL_NUM_POINTS, &g_PointNum);
	
	g_Waveform = (double*)realloc(g_Waveform, g_PointNum * sizeof(double));
	
	
	scopeVertical("0", 5.0, SCOPE_1_MEG_OHM);
	scopeFrequency("", sample_rate, g_PointNum);
	scopeTrigger("", 0.0, SCOPE_POSITIVE);
	
	int status = scopeStartRead("0", g_Waveform, g_PointNum);
	
	if (status == 0) {
		DeleteGraphPlot(panelHandle, PANEL_GRAPH, -1, VAL_IMMEDIATE_DRAW);
		PlotY(panelHandle, PANEL_GRAPH, g_Waveform, g_PointNum, VAL_DOUBLE, VAL_THIN_LINE, VAL_EMPTY_SQUARE, VAL_SOLID, 1, VAL_RED);
		
		calcFFT(g_Waveform, g_PointNum, sample_rate);
	} else {
		printf("ERROR, Cannot read Oscilloscope!\n");
	}												 
}


void CloseDevices() {
	if (!g_DevicesOpened) return;
	
	if (g_IsRunning) {
		fgenStop();
		g_IsRunning = 0;
		
	}
	
	fgenClose();
	scopeClose();
	
	if (g_Waveform != NULL) {
		free(g_Waveform);
		g_Waveform = NULL;
	}
	
	if(g_Waveform != NULL) {free(g_Waveform); g_Waveform = NULL; }
	if(g_Spectrum != NULL) {free(g_Spectrum); g_Spectrum = NULL; }
	if(g_Freqs != NULL) {free(g_Freqs); g_Freqs = NULL; }
	
	g_DevicesOpened = 0;   
}



void PlotFreqResponse(double *wfm, int total_points, int f_steps) {
	int points_per_step = total_points / f_steps;
	double *amp = (double*)malloc(f_steps * sizeof(double));
	double *freqs = (double*)malloc(f_steps * sizeof(double));

	double fmin, fmax;
	GetCtrlVal(panelHandle, PANEL_F_MIN, &fmin);
	GetCtrlVal(panelHandle, PANEL_F_MAX, &fmax);
	
	double f_step = (fmax-fmin)/f_steps;
	
	for (int i = 0; i < f_steps; i++) {
		double max_amp = 0.0;
		
		
		for (int j = 0; j < points_per_step; j++) {
			int idx = i * points_per_step + j;
			if (idx < total_points) {
				if (fabs(wfm[idx]) > max_amp) {
					max_amp=fabs(wfm[idx]);
				}
			}
		}
	   	amp[i] = max_amp;
		freqs[i] = fmin+i*f_step;
	}
	
	DeleteGraphPlot(panelHandle, PANEL_FOURIER, -1, VAL_IMMEDIATE_DRAW);
	PlotXY(panelHandle, PANEL_FOURIER, freqs, amp, f_steps, VAL_DOUBLE, VAL_DOUBLE, VAL_THIN_LINE, VAL_EMPTY_SQUARE, VAL_SOLID, 1, VAL_GREEN);
	free(amp);
	free(freqs);
}
		
void sweep() {
	double fmin;
	double fmax;
	double step_dur;
	int f_steps;
	
	int total_points;
	double sample_rate;
	
	GetCtrlVal(panelHandle, PANEL_F_MIN, &fmin);
	GetCtrlVal(panelHandle, PANEL_F_MAX, &fmax);
	GetCtrlVal(panelHandle, PANEL_STEP_DUR, &step_dur);
	GetCtrlVal(panelHandle, PANEL_F_STEPS, &f_steps);
	
	GetCtrlVal(panelHandle, PANEL_NUM_POINTS, &total_points);
	GetCtrlVal(panelHandle, PANEL_SAMPLE_RATE, &sample_rate);
	
	
	double *freqList = (double*)malloc(f_steps * sizeof(double));
	double *timeList = (double*)malloc(f_steps * sizeof(double));

	fgenGenerateFreqList(f_steps, fmin, fmax, step_dur, freqList, timeList);
	
	
	
	scopeFrequency("", sample_rate, total_points);
	scopeVertical("0", 5.0, SCOPE_1_MEG_OHM);
	scopeTrigger("TRIG", 1.0, SCOPE_POSITIVE);
	
	//fgenExportTrig("PFI0");     
	
	if (g_Waveform == NULL) g_Waveform = (double*)malloc(total_points*sizeof(double));
	else g_Waveform = (double*)realloc(g_Waveform, total_points*sizeof(double));
	
	fgenStart(FGEN_SINE, 2.0, f_steps, freqList, timeList);        
	
	int status = scopeStartRead("0", g_Waveform, total_points);
	
	if (status == 0) {
		DeleteGraphPlot(panelHandle, PANEL_GRAPH, -1, VAL_IMMEDIATE_DRAW);
		PlotY(panelHandle, PANEL_GRAPH, g_Waveform, total_points, VAL_DOUBLE, VAL_THIN_LINE, VAL_EMPTY_SQUARE, VAL_SOLID, 1, VAL_RED);
		//calcFFT(g_Waveform, total_points, sample_rate);
		PlotFreqResponse(g_Waveform, total_points, f_steps);
	} else {
		printf("Read error\n");
	}
	free(freqList);
	free(timeList);
	
	
	fgenStop();
	g_IsRunning = 1;
}


int main(int argc, char *argv[]) {
	int error = 0;
	
	nullChk (InitCVIRTE (0, argv, 0));
    errChk (panelHandle = LoadPanel (0, "Lab_06_1.uir", PANEL));
	
	if (InitDevices() != 0) {
		MessagePopup("Error", "Cannot init devices");
		DiscardPanel(panelHandle);
		return  1;
	}
	SetCtrlAttribute(panelHandle, PANEL_TIMER, ATTR_ENABLED, 0);
	
	errChk (DisplayPanel (panelHandle));
    errChk (RunUserInterface ());
	
Error:
	SetCtrlAttribute(panelHandle, PANEL_TIMER, ATTR_ENABLED, 0);
	
	if (g_IsRunning) StopGeneration();
	CloseDevices();
	DiscardPanel(panelHandle);
	return 0;
}


int CVICALLBACK panelCB(int panel, int event, void *callbackData, int eventData1, int eventData2)
{
    if (event == EVENT_CLOSE)
        QuitUserInterface (0); // вроде бы ивент закрыти€ обрабатываетс€, но окно не закрываетс€, по неведомой мне причине.
    return 0;
}


int CVICALLBACK TimerCB(int panel, int control, int event, void *callbackData, int eventData1, int eventData2) {
	if (event != EVENT_TIMER_TICK) return 0;
	
	ReadPlotWaveForm();
	return 0;
}

int CVICALLBACK StartBtnCB(int panel, int control, int event, void *callbackData, int eventData1, int eventData2) {
	if (event != EVENT_COMMIT) return 0;
	
	StartGeneration();
	SetCtrlAttribute(panelHandle, PANEL_TIMER, ATTR_ENABLED, 1);
	return 0;
}

int CVICALLBACK StopBtnCB(int panel, int control, int event, void *callbackData, int eventData1, int eventData2) {
	if (event != EVENT_COMMIT) return 0;
	
	StopGeneration();
	SetCtrlAttribute(panelHandle, PANEL_TIMER, ATTR_ENABLED, 0);
	return 0;
}

int CVICALLBACK SweepBtnCB(int panel, int control, int event, void *callbackData, int eventData1, int eventData2) {    
	if (event != EVENT_COMMIT) return 0;
	
	SetCtrlAttribute(panelHandle, PANEL_TIMER, ATTR_ENABLED, 0);
	
	sweep();
	return 0;
	
	
}

