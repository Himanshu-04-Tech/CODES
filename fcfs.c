#include<stdio.h>
struct Process
{
    int PID, AT, BT, CT, TAT, WT;
};
void fcfs(){
    int n;
    printf("Enter number of process:-");
    scanf("%d", &n);

    struct Process P[n];

    for(int i=0;i<n;i++){
        int Process_ID,Arrival_Time,Burst_time;
        printf("Enter Processor Number:-");
        scanf("%d",&Process_ID);
        P[i].PID=Process_ID;

        printf("Enter Arrival time of process(ms):-");
        scanf("%d",&Arrival_Time);
        P[i].AT=  Arrival_Time;

        printf("Enter Burst Time(ms):-");
        scanf("%d",&Burst_time);
        P[i].BT=Burst_time;

        if(i==0){
            P[i].CT= Burst_time;
        }
        else{
            P[i].CT = P[i-1].CT+Burst_time;
        }
        P[i].TAT= (P[i].CT-Arrival_Time);
        P[i].WT = (P[i].TAT-Burst_time);
    }

    printf("Process_num\tArrival_Time\tBurst_Time\tCompletion_Tie\tTurn_Around_Time\tWaiting_Time\n");
    for(int i=0;i<n;i++){
        // cout<<PID[i]<<"\t\t"<<AT[i]<<"\t\t"<<BT[i]<<"\t\t"<<CT[i]<<"\t\t"<<TAT[i]<<"\t\t\t"<<WT[i]<<"\n";
        printf("%d\t\t%d\t\t%d\t\t%d\t\t%D\t\t%d",P[i].PID,P[i].AT,P[i].BT,P[i].CT,P[i].TAT,P[i].WT);
    }
    float avg_WT=0;
    float avg_TAT=0;
    for(int i=0;i<n;i++){
        avg_WT+=P[i].WT;
        avg_TAT+=P[i].TAT;
    }
    printf("\nAverage waiting time for these processes is :- %d ms",(avg_WT/n));
    printf("\nAverage Turn Around Time for the processes is:- %d ms",(avg_TAT/n));
}
int main(){
    fcfs();
    return 0;
}
//At=0
//BT 3 3 24
//BT 24 3 3 