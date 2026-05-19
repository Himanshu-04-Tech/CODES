#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>

char M[100][4]; 
char IR[4];     
char R[4];      
int IC;         
bool C;        
int SI;         

FILE *fin, *fout;

void Read();
void Write();
void Terminate();
void init();
void Load();
void StartExecution();
void MOS();
void ExecuteProgram();

void printM() {
    printf("\n----- MEMORY DUMP -----\n");
    for (int i = 0; i < 100; i++) {
        printf("%02d : ", i);  // address

        for (int j = 0; j < 4; j++) {
            printf("%c ", M[i][j]);
        }

        printf("\n");
    }
    printf("------------------------\n");
}
void init()
{
    for (int i = 0; i < 100; i++)
        for (int j = 0; j < 4; j++)
            M[i][j] = ' ';

    for (int i = 0; i < 4; i++)
    {
        IR[i] = ' ';
        R[i] = ' ';
    }

    IC = 0;
    C = false;
}
void Load()
{
    char line[100];
    int m = 0;

    fin = fopen("../input.txt", "r");
    fout = fopen("output.txt", "w");

    if (fin == NULL)
    {
        printf("File not found\n");
        exit(0);
    }

    while (fgets(line, sizeof(line), fin))
    {
        if (strncmp(line, "$AMJ", 4) == 0)
        {
         init();
            m = 0;
        }
        else if (strncmp(line, "$DTA", 4) == 0)
        {
            StartExecution();
        }
        else if (strncmp(line, "$END", 4) == 0)
        {
            continue;
        }
        else
        {
            int k = 0;

            while (line[k] != '\0' && line[k] != '\n')
            {
                if (line[k] == 'H')
                {
                    M[m][0] = 'H';
                    M[m][1] = ' ';
                    M[m][2] = ' ';
                    M[m][3] = ' ';
                    k += 1;
                }
                else
                {
                    for (int j = 0; j < 4; j++)
                    {
                        if (line[k] != '\0' && line[k] != '\n')
                            M[m][j] = line[k++];
                        else
                            M[m][j] = ' ';
                    }
                }
                m++;
            }
            
        }
        printM();
    }

    fclose(fin);
    fclose(fout);
}
void StartExecution()
{
    IC = 0;
    ExecuteProgram();
}
void ExecuteProgram()
{
    while (1)
    {
        for (int i = 0; i < 4; i++)
            IR[i] = M[IC][i];

        IC++;

        if (IR[0] == 'L' && IR[1] == 'R')
        {
            int addr = (IR[2] - '0') * 10 + (IR[3] - '0');

            for (int i = 0; i < 4; i++)
                R[i] = ' ';

            for (int i = 0; i < 4; i++)
                R[i] = M[addr][i];
        }

        else if (IR[0] == 'S' && IR[1] == 'R')
        {
            int addr = (IR[2] - '0') * 10 + (IR[3] - '0');
            for (int i = 0; i < 4; i++)
                M[addr][i] = R[i];
        }

        else if (IR[0] == 'C' && IR[1] == 'R')
        {
            int addr = (IR[2] - '0') * 10 + (IR[3] - '0');

            char reg[5], mem[5];

            for (int i = 0; i < 4; i++)
            {
                reg[i] = R[i];
                mem[i] = M[addr][i];
            }
            reg[4] = '\0';
            mem[4] = '\0';
            for (int i = 3; i >= 0; i--)
            {
                if (reg[i] == ' ')
                    reg[i] = '\0';
                else
                    break;
            }
            for (int i = 3; i >= 0; i--)
            {
                if (mem[i] == ' ')
                    mem[i] = '\0';
                else
                    break;
            }
            if (strcmp(reg, mem) == 0)
                C = true;
            else
                C = false;
        }
        else if (IR[0] == 'B' && IR[1] == 'T')
        {
            int addr = (IR[2] - '0') * 10 + (IR[3] - '0');

            if (C == true)
                IC = addr;
        }
        else if (IR[0] == 'G' && IR[1] == 'D')
        {
            SI = 1;
            MOS();
        }
        else if (IR[0] == 'P' && IR[1] == 'D')
        {
            SI = 2;
            MOS();
        }
        else if (IR[0] == 'H')
        {
            SI = 3;
            MOS();
            return; 
        }
    }
}
void MOS()
{
    if (SI == 1)
        Read();
    else if (SI == 2)
        Write();
    else if (SI == 3)
        Terminate();
}
void Read()
{
    char line[100];
    int loc = (IR[2] - '0') * 10 + (IR[3] - '0');

    if (fgets(line, sizeof(line), fin) == NULL)
    {
        printf("Out of data\n");
        return;
    }

    line[strcspn(line, "\n")] = '\0';

    for (int i = 0; i < 10; i++)
        for (int j = 0; j < 4; j++)
            M[loc + i][j] = ' ';

    int i = 0;
    int j = 0;

    while (line[i] != '\0')
    {
        M[loc][j] = line[i];
        i++;
        j++;

        if (j == 4)
        {
            j = 0;
            loc++;
        }
    }
    while (j != 0 && j < 4)
    {
        M[loc][j] = ' ';
        j++;
    }
}
void Write()
{
    int loc = (IR[2] - '0') * 10 + (IR[3] - '0');

    for (int i = 0; i < 10; i++)
    {
        int empty = 1;

        for (int j = 0; j < 4; j++)
        {
            if (M[loc][j] != ' ')
            {
                fputc(M[loc][j], fout);
                empty = 0;
            }
        }
        if (empty)
            break; 
        loc++;
    }
    fputc('\n', fout);
}
void Terminate()
{
    fprintf(fout, "\n\n");
}
int main()
{
    Load();
    printf("Execution Completed\n");
    return 0;
}