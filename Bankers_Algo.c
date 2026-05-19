#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>

struct Process
{
    int AllocatedR[3];
    int NeededR[3]; 
    int MaximumR[3];
    bool completed;
};

void BankerAlgo()
{
    int n;
    printf("Enter number of Processes:-");
    scanf("%d", &n);

    int ResourcesInstanceValue[3];
    int AvlResources[3];
    int CompletedProcess[n];

    struct Process *P;

    P = (struct Process *)malloc(n * sizeof(struct Process));
    if (P == NULL)
    {
        printf("Memory Allocation failed");
        return;
    }

    printf("\nEnter Resources Instances:- ");

    for (int i = 0; i < n; i++)
    {
        P[i].completed = false;
        CompletedProcess[i] = -1;
    }
    for (int i = 0; i < 3; i++)
    {
        printf("\nEnter %d Resource Instance Value:- ", i + 1);
        scanf("%d", &ResourcesInstanceValue[i]);
    }

    for (int i = 0; i < n; i++)
    {
        printf("\nProcess %d", i+1);

        for (int j = 0; j < 3; j++)
        {
            printf("\nEnter Allocated R[%d]:- ", j);
            scanf("%d", &P[i].AllocatedR[j]);
        }

        for (int j = 0; j < 3; j++)
        {
            printf("\nEnter Maximum R[%d]:- ", j);
            scanf("%d", &P[i].MaximumR[j]);
        }

        for (int j = 0; j < 3; j++)
        {
            P[i].NeededR[j] = P[i].MaximumR[j] - P[i].AllocatedR[j];
        }
    }

    for (int i = 0; i < 3; i++)
    {
        int sumOfAlloc = 0;
        for (int j = 0; j < n; j++)
        {
            sumOfAlloc += P[j].AllocatedR[i];
        }
        AvlResources[i] = ResourcesInstanceValue[i] - sumOfAlloc;
    }
    int count = 0;
    while (count != n)
    {
        bool progress = false; 
        for (int i = 0; i < n; i++)
        {
            if (P[i].completed) continue;

            bool canExecute = true;
            for (int j = 0; j < 3; j++)
            {
                if (P[i].NeededR[j] > AvlResources[j])
                {
                    canExecute = false;
                    break;
                }
            }
            if (canExecute)
            {
                CompletedProcess[count] = i;
                P[i].completed = true;
                count++;

                for (int k = 0; k < 3; k++)
                {
                    AvlResources[k] += P[i].AllocatedR[k];
                }

                progress = true;
            }
        }
        if (!progress) 
            break;
    }
    if (count == n)
    {
        printf("\nSafe State.\nNo Deadlock occured");
        printf("\nOrder of Completion:- ");
        for (int i = 0; i < n; i++)
        {
            printf("P%d ", CompletedProcess[i]);
        }
    }
    else
    {
        printf("\nUnsafe State\nDeadlock Occured");
    }

    free(P);
}
int main()
{
    BankerAlgo();
    return 0;
}