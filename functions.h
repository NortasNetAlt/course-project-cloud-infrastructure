#ifndef FUNCTIONS_H
#define FUNCTIONS_H

#define MAX_N 100

typedef struct {
    int time;
    float q_iop;
    float q_srv;
    float q_ram;
    int ok_iop;
    int ok_srv;
    int ok_ram;
    int state_iop;
    int state_srv;
    int state_ram;
    int incident;
} AnalysisResult;

typedef struct {
    int time;
    int type;
    float value;
    int count;
    int duration;
} Incident;

int load_from_file(const char *filename, int times[], float iop[], float srv[], float ram[], int max_n);
float calc_relative_change(float prev, float curr, int *ok);
int get_state(float q, float threshold);
int check_incident(int s_iop, int s_srv, int s_ram);
int analyze_all(const int times[], const float iop[], const float srv[], const float ram[],
                int n, int k, float threshold, AnalysisResult results[], Incident incidents[]);
int save_incidents(const char *filename, const Incident incidents[], int inc_count, int k, float threshold);

#endif
