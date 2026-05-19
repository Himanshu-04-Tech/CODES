#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

struct process
{
    int PID , AT , BT , CT , WT , TAT;
    bool completed , taken;
};

struct Node
{
    struct process *p;
    struct Node *next;
};

struct Node *front = NULL;
struct Node *rear = NULL;

void enqueue(struct process *pr)
{
    struct Node *temp = (struct Node *)malloc(sizeof(struct Node));
    temp->p = pr;
    temp->next = NULL;

    if (rear == NULL)
    {
        front = rear = temp;
        return;
    }

    rear->next = temp;
    rear = temp;
}

struct process *dequeue()
{
    if (front == NULL)
        return NULL;

    struct Node *temp = front;
    struct process *pr = temp->p;

    front = front->next;

    if (front == NULL)
        rear = NULL;

    free(temp);

    return pr;
}

bool isEmpty()
{
    return front == NULL;
}

int main()
{
    int n;
    printf("Enter number of processes: ");
    scanf("%d", &n);

    int TQ;
    printf("Enter Time Quantum: ");
    scanf("%d", &TQ);

    struct process *s = malloc(n * sizeof(struct process));
    struct process *original = malloc(n * sizeof(struct process));

    int currenttime = 0;
    int completed = 0;

    for (int i = 0; i < n; i++)
    {
        s[i].PID = i + 1;
        original[i].PID = i + 1;

        printf("\nProcess %d\n", i + 1);

        printf("Arrival Time: ");
        scanf("%d", &s[i].AT);
        original[i].AT = s[i].AT;

        printf("Burst Time: ");
        scanf("%d", &s[i].BT);
        original[i].BT = s[i].BT;

        s[i].completed = false;
        s[i].taken = false;
    }

    for (int i = 0; i < n - 1; i++)
    {
        for (int j = 0; j < n - 1 - i; j++)
        {
            if (s[j].AT > s[j + 1].AT)
            {
                struct process temp = s[j];
                s[j] = s[j + 1];
                s[j + 1] = temp;
            }
        }
    }

    enqueue(&s[0]);
    s[0].taken = true;

    while (completed < n)
    {
        if (isEmpty())
        {
            currenttime++;

            for (int i = 0; i < n; i++)
            {
                if (!s[i].taken && s[i].AT <= currenttime)
                {
                    enqueue(&s[i]);
                    s[i].taken = true;
                }
            }

            continue;
        }

        struct process *p = front->p;

        if (p->BT <= TQ)
        {
            currenttime += p->BT;
            p->BT = 0;
            p->completed = true;

            p->CT = currenttime;
            p->TAT = p->CT - p->AT;
            p->WT = p->TAT - original[p->PID - 1].BT;

            completed++;
        }
        else
        {
            p->BT -= TQ;
            currenttime += TQ;
        }

        for (int i = 0; i < n; i++)
        {
            if (!s[i].taken && s[i].AT <= currenttime)
            {
                enqueue(&s[i]);
                s[i].taken = true;
            }
        }

        if (!p->completed)
        {
            enqueue(dequeue());
        }
        else
        {
            dequeue();
        }
    }

    printf("\nPID\tAT\tBT\tCT\tTAT\tWT\n");

    for (int i = 0; i < n; i++)
    {
        printf("%d\t%d\t%d\t%d\t%d\t%d\n",s[i].PID,s[i].AT,original[i].BT,s[i].CT,s[i].TAT,s[i].WT);
    }

    return 0;
}