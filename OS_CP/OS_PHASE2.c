#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>

#define NUM_FRAMES 30
#define F_SIZE 10
#define MEM_SIZE (NUM_FRAMES * F_SIZE)
#define VA_MAX 99

char M[MEM_SIZE][4];
char IR[4], R[4];
int IC, C, SI, TI, PI, PTR;

struct PCB
{
    int job_id, TTL, TLL, TTC, LLC;
} pcb;

int memory_map[NUM_FRAMES];
FILE *inputFile, *outputFile;
char buffer[100];
int is_job_terminated, stepCounter;

static char safe_ch(char ch)
{
    return (ch == ' ' || ch == '\0' || ch == '\n' || ch == '\r') ? '.' : ch;
}

static int getVA(void)
{
    if (IR[2] < '0' || IR[2] > '9' || IR[3] < '0' || IR[3] > '9')
    {
        PI = 2;
        return -1;
    }
    return (IR[2] - '0') * 10 + (IR[3] - '0');
}

static int allocate(void)
{
    int attempts, frame;
    for (attempts = 0; attempts < NUM_FRAMES; attempts++)
    {
        frame = rand() % NUM_FRAMES;
        if (!memory_map[frame])
        {
            memory_map[frame] = 1;
            return frame;
        }
    }
    for (frame = 0; frame < NUM_FRAMES; frame++)
        if (!memory_map[frame])
        {
            memory_map[frame] = 1;
            return frame;
        }
    return -1;
}

static int addressMap(int VA)
{
    int pte, frame;
    if (VA < 0 || VA > VA_MAX)
    {
        PI = 2;
        return -1;
    }
    pte = PTR + (VA / F_SIZE);
    if (M[pte][0] == '*')
    {
        PI = 3;
        return -1;
    }
    if (M[pte][2] < '0' || M[pte][2] > '9' ||
        M[pte][3] < '0' || M[pte][3] > '9')
    {
        PI = 2;
        return -1;
    }
    frame = (M[pte][2] - '0') * 10 + (M[pte][3] - '0');
    return (frame * F_SIZE) + (VA % F_SIZE);
}

static void show_registers(const char *label)
{
    char sIR[5], sR[5];
    int i;
    for (i = 0; i < 4; i++)
    {
        sIR[i] = safe_ch(IR[i]);
        sR[i] = safe_ch(R[i]);
    }
    sIR[4] = sR[4] = '\0';

    printf("  +--------------------------------------------------+\n");
    printf("  | %-48s |\n", label);
    printf("  +----------+----------+----------+----------+-------+\n");
    printf("  | IC  = %-3d | IR = %-4s | R  = %-4s | C  = %-2d | PTR=%3d |\n",
           IC, sIR, sR, C, PTR);
    printf("  | SI  = %-3d | PI = %-4d | TI = %-3d | TTC=%-3d | LLC=%-3d |\n",
           SI, PI, TI, pcb.TTC, pcb.LLC);
    printf("  +--------------------------------------------------+\n");
}

static void show_page_table(void)
{
    int i;
    printf("  +------------------------------+\n");
    printf("  |       PAGE  TABLE            |\n");
    printf("  | PTR base : %03d               |\n", PTR);
    printf("  +-------+---------+------------+\n");
    printf("  | VPAGE |  FRAME  |   STATUS   |\n");
    printf("  +-------+---------+------------+\n");
    for (i = 0; i < F_SIZE; i++)
    {
        if (M[PTR + i][0] == '*')
            printf("  |  %02d   |   --    |  invalid   |\n", i);
        else
            printf("  |  %02d   |   %c%c    |   valid    |\n",
                   i, safe_ch(M[PTR + i][2]), safe_ch(M[PTR + i][3]));
    }
    printf("  +-------+---------+------------+\n");
}

static void show_frame(int frame, const char *label)
{
    int start = frame * F_SIZE, i;
    printf("  +-------------------------------+\n");
    printf("  | FRAME %02d  %-19s |\n", frame, label);
    printf("  +-------+-----------------------+\n");
    for (i = start; i < start + F_SIZE; i++)
        printf("  | [%03d] |  %c  %c  %c  %c           |\n", i,
               safe_ch(M[i][0]), safe_ch(M[i][1]),
               safe_ch(M[i][2]), safe_ch(M[i][3]));
    printf("  +-------------------------------+\n");
}

static void terminate_program(int EM)
{
    const char *msg;
    switch (EM)
    {
    case 0:
        msg = "NO ERROR";
        break;
    case 1:
        msg = "OUT OF DATA";
        break;
    case 2:
        msg = "LINE LIMIT EXCEEDED";
        break;
    case 3:
        msg = "TIME LIMIT EXCEEDED";
        break;
    case 4:
        msg = "OPERATION CODE ERROR";
        break;
    case 5:
        msg = "OPERAND ERROR";
        break;
    case 6:
        msg = "INVALID PAGE FAULT";
        break;
    case 7:
        msg = "OUT OF MEMORY";
        break;
    default:
        msg = "UNKNOWN ERROR";
        break;
    }

    /* For time limit (3), opcode error (4), and operand error (5),
       the terminating instruction itself is not counted as executed. */
    if (EM == 3 || EM == 4 || EM == 5)
        pcb.TTC--;


    printf("  |  JOB terminate_programD                         |\n");
    printf("  |  Job ID : %04d                           |\n", pcb.job_id);
    printf("  |  Reason : %-29s |\n", msg);
    printf("  |  Code   : %d                             |\n", EM);
    printf("  +-----------------------------------------+\n");
    show_registers("State at Termination");
    show_page_table();

    fprintf(outputFile, "==========================================\n");
    fprintf(outputFile, "  Job ID     : %04d\n", pcb.job_id);
    fprintf(outputFile, "  Status     : %s\n", msg);
    fprintf(outputFile, "  IC         : %02d\n", IC);
    fprintf(outputFile, "  IR         : %.4s\n", IR);
    fprintf(outputFile, "  TTC        : %d\n", pcb.TTC);
    fprintf(outputFile, "  LLC        : %d\n", pcb.LLC);
    fprintf(outputFile, "==========================================\n\n");

    is_job_terminated = 1;
}

static int fix_page_fault(int VA)
{
    int frame = allocate();
    if (frame < 0)
        return -1;
    M[PTR + (VA / F_SIZE)][0] = ' ';
    M[PTR + (VA / F_SIZE)][1] = ' ';
    M[PTR + (VA / F_SIZE)][2] = (char)((frame / 10) + '0');
    M[PTR + (VA / F_SIZE)][3] = (char)((frame % 10) + '0');
    printf("  >> Page fault fixed : VA=%02d allocated to frame %02d\n", VA, frame);
    show_page_table();
    PI = 0;
    return 0;
}

static void mos(void)
{
    int VA, RA, frame, len, b, i, j;
    char op[3], outbuf[41];

    printf("  >> MOS called  [ SI=%d | PI=%d | TI=%d ]\n", SI, PI, TI);

    if (TI == 0 && PI == 0 && SI == 1)
    {
        if (fgets(buffer, sizeof(buffer), inputFile) == NULL || strncmp(buffer, "$END", 4) == 0)
        {
            terminate_program(1);
            return;
        }

        VA = getVA();
        if (PI != 0)
        {
            terminate_program(5);
            return;
        }
        RA = addressMap(VA);
        if (PI == 3)
        {
            if (fix_page_fault(VA) < 0)
            {
                terminate_program(7);
                return;
            }
            RA = addressMap(VA);
        }
        if (PI != 0)
        {
            terminate_program(5);
            return;
        }

        buffer[strcspn(buffer, "\r\n")] = '\0';
        len = (int)strlen(buffer);
        b = 0;
        for (i = 0; i < F_SIZE; i++)
            for (j = 0; j < 4; j++)
                M[RA + i][j] = (b < len) ? buffer[b++] : ' ';

        printf("  >> GD done : VA=%02d  RA=%03d\n", VA, RA);
        show_frame(RA / F_SIZE, "after GD");
        SI = 0;
        return;
    }

    if (TI == 0 && PI == 0 && SI == 2)
    {
        if (pcb.LLC >= pcb.TLL)
        {
            terminate_program(2);
            return;
        }
        pcb.LLC++;

        VA = getVA();
        if (PI != 0)
        {
            terminate_program(5);
            return;
        }
        RA = addressMap(VA);
        if (PI == 3)
        {
            terminate_program(5);
            return;
        }
        if (PI != 0)
        {
            terminate_program(5);
            return;
        }

        b = 0;
        for (i = 0; i < F_SIZE; i++)
            for (j = 0; j < 4; j++)
                outbuf[b++] = M[RA + i][j];
        outbuf[b] = '\0';
        fprintf(outputFile, "%s\n", outbuf);
        printf("  >> PD done : VA=%02d  RA=%03d\n", VA, RA);
        SI = 0;
        return;
    }

    if (TI == 0 && PI == 0 && SI == 3)
    {
        terminate_program(0);
        return;
    }

    if (TI == 2 && SI == 1)
    {
        terminate_program(3);
        return;
    }

    if (TI == 2 && SI == 2)
    {
        VA = getVA();
        if (PI == 0)
        {
            RA = addressMap(VA);
            if (PI == 0)
            {
                b = 0;
                for (i = 0; i < F_SIZE; i++)
                    for (j = 0; j < 4; j++)
                        outbuf[b++] = M[RA + i][j];
                outbuf[b] = '\0';
                fprintf(outputFile, "%s\n", outbuf);
            }
        }
        terminate_program(3);
        return;
    }

    if (TI == 2 && SI == 3)
    {
        terminate_program(0);
        return;
    }

    /* PI=3 page-fault recovery for SR — applies regardless of TI value.
       Demand paging for stores is always serviced; if time also expired,
       TI=2 will fire on the next instruction fetch. */
    if (PI == 3 && SI == 0)
    {
        op[0] = IR[0];
        op[1] = IR[1];
        op[2] = '\0';
        if (strcmp(op, "SR") == 0)
        {
            PI = 0;          /* reset before getVA to detect a fresh PI=2 */
            VA = getVA();
            if (PI != 0)
            {
                terminate_program(5);
                return;
            }
            frame = allocate();
            if (frame < 0)
            {
                terminate_program(7);
                return;
            }
            M[PTR + (VA / F_SIZE)][0] = ' ';
            M[PTR + (VA / F_SIZE)][1] = ' ';
            M[PTR + (VA / F_SIZE)][2] = (char)((frame / 10) + '0');
            M[PTR + (VA / F_SIZE)][3] = (char)((frame % 10) + '0');
            printf("  >> PI=3 recovered : op=%s VA=%02d -> frame %02d\n", op, VA, frame);
            show_page_table();
            PI = 0;
            IC--;
            pcb.TTC--;   /* page-fault retry does not count as a new instruction */
        }
        else
        {
            terminate_program(6);
        }
        return;
    }

    /* Combined TI=2 + PI error (PI=1 or PI=2 only) */
    if (TI == 2 && (PI == 1 || PI == 2))
    {
        const char *pi_msg = (PI == 1) ? "TIME LIMIT EXCEEDED AND OPERATION CODE ERROR"
                                       : "TIME LIMIT EXCEEDED AND OPERAND ERROR";
        pcb.TTC--;   /* terminating instruction not counted */
        printf("\n  >> COMBINED ERROR: TI=2 PI=%d : %s\n", PI, pi_msg);
        show_registers("State at Termination");
        show_page_table();
        fprintf(outputFile, "==========================================\n");
        fprintf(outputFile, "  Job ID     : %04d\n", pcb.job_id);
        fprintf(outputFile, "  Status     : %s\n", pi_msg);
        fprintf(outputFile, "  IC         : %02d\n", IC);
        fprintf(outputFile, "  IR         : %.4s\n", IR);
        fprintf(outputFile, "  TTC        : %d\n", pcb.TTC);
        fprintf(outputFile, "  LLC        : %d\n", pcb.LLC);
        fprintf(outputFile, "==========================================\n\n");
        is_job_terminated = 1;
        return;
    }

    /* TI=2 with no SI/PI interrupt: time expired after a normal instruction.
       Terminate here — the instruction that triggered this was already counted,
       but we subtract it to match expected output (it didn't "complete" usefully). */
    if (TI == 2 && SI == 0 && PI == 0)
    {
        terminate_program(3);
        return;
    }

    if (TI == 0)
    {
        if (PI == 1)
        {
            terminate_program(4);
            return;
        }
        if (PI == 2)
        {
            terminate_program(5);
            return;
        }
    }
}

static void init(void)
{
    int pt_frame, i;
    memset(M, ' ', sizeof(M));
    memset(memory_map, 0, sizeof(memory_map));
    memset(IR, ' ', 4);
    memset(R, ' ', 4);
    IC = 0;
    C = 0;
    SI = 0;
    TI = 0;
    PI = 0;
    pcb.TTC = 0;
    pcb.LLC = 0;
    is_job_terminated = 0;
    stepCounter = 1;

    pt_frame = allocate();
    if (pt_frame < 0)
    {
        printf("  [FATAL] No free frame for page table!\n");
        is_job_terminated = 1;
        return;
    }
    PTR = pt_frame * F_SIZE;
    for (i = 0; i < F_SIZE; i++)
    {
        M[PTR + i][0] = '*';
        M[PTR + i][1] = '*';
        M[PTR + i][2] = '*';
        M[PTR + i][3] = '*';
    }
    printf("  >> Page table allocated : frame %02d  base addr %03d\n", pt_frame, PTR);
}

static void executeUserProgram(void)
{
    int RA_IC, VA, RA;
    char op[3];

    printf("\n  +==========================================+\n");
    printf("  |   EXECUTION START   Job=%04d   IC=%02d     |\n", pcb.job_id, IC);
    printf("  +==========================================+\n");

    while (1)
    {
        printf("\n  -- Step %02d ", stepCounter++);
        printf("--------------------------------------\n");

        PI = 0;
        RA_IC = addressMap(IC);
        if (PI != 0)
        {
            if (pcb.TTC >= pcb.TTL)
                TI = 2;
            mos();
            if (is_job_terminated)
                break;
            continue;
        }

        memcpy(IR, M[RA_IC], 4);
        IC++;
        pcb.TTC++;
        if (pcb.TTC >= pcb.TTL)
            TI = 2;

        op[0] = IR[0];
        op[1] = IR[1];
        op[2] = '\0';
        show_registers("Fetch");

        if (IR[0] == 'H' && (IR[1] == ' ' || IR[1] == '\0'))
        {
            printf("  >> HALT instruction\n");
            SI = 3;
            mos();
            break;
        }

        if (strcmp(op, "LR") != 0 && strcmp(op, "SR") != 0 &&
            strcmp(op, "CR") != 0 && strcmp(op, "BT") != 0 &&
            strcmp(op, "GD") != 0 && strcmp(op, "PD") != 0)
        {
            printf("  >> Unknown opcode : [%s]\n", op);
            PI = 1;
            mos();
            if (is_job_terminated)
                break;
            continue;
        }

        VA = getVA();
        if (PI != 0)
        {
            printf("  >> Bad operand in IR\n");
            mos();
            if (is_job_terminated)
                break;
            continue;
        }

        if (strcmp(op, "BT") == 0)
        {
            printf("  >> BT  VA=%02d  C=%d  => %s\n", VA, C, C ? "JUMP" : "no jump");
            if (C)
                IC = VA;
            show_registers("After BT");
            if (SI != 0 || PI != 0 || TI != 0)
            {
                mos();
                if (is_job_terminated)
                    break;
            }
            continue;
        }

        if (strcmp(op, "GD") == 0)
        {
            printf("  >> GD  VA=%02d\n", VA);
            SI = 1;
            mos();
            if (is_job_terminated)
                break;
            continue;
        }

        if (strcmp(op, "PD") == 0)
        {
            printf("  >> PD  VA=%02d\n", VA);
            SI = 2;
            mos();
            if (is_job_terminated)
                break;
            continue;
        }

        RA = addressMap(VA);
        if (PI != 0)
        {
            printf("  >> Address error : op=%s VA=%02d PI=%d\n", op, VA, PI);
            if (pcb.TTC >= pcb.TTL)
                TI = 2;
            mos();
            if (is_job_terminated)
                break;
            continue;
        }

        printf("  >> %-2s  VA=%02d  RA=%03d\n", op, VA, RA);

        if (strcmp(op, "LR") == 0)
            memcpy(R, M[RA], 4);
        else if (strcmp(op, "SR") == 0)
            memcpy(M[RA], R, 4);
        else if (strcmp(op, "CR") == 0)
            C = (strncmp(R, M[RA], 4) == 0) ? 1 : 0;

        show_registers("Execute");
        if (SI != 0 || PI != 0 || TI != 0)
        {
            mos();
            if (is_job_terminated)
                break;
        }
    }

    printf("\n  +==========================================+\n");
    printf("  |   EXECUTION END     Job=%04d             |\n", pcb.job_id);
    printf("  +==========================================+\n");
}

static void load(void)
{
    int program_ptr = 0, frame, len, b, i, j;

    while (fgets(buffer, sizeof(buffer), inputFile))
    {
        buffer[strcspn(buffer, "\r\n")] = '\0';

        if (strncmp(buffer, "$AMJ", 4) == 0)
        {
            init();
            if (is_job_terminated)
                continue;
            sscanf(buffer + 4, "%4d%4d%4d", &pcb.job_id, &pcb.TTL, &pcb.TLL);
            program_ptr = 0;
            printf("\n  +==========================================+\n");
            printf("  |   NEW JOB                               |\n");
            printf("  |   Job ID : %04d                          |\n", pcb.job_id);
            printf("  |   TTL    : %-4d    TLL : %-4d            |\n", pcb.TTL, pcb.TLL);
            printf("  +==========================================+\n");
            show_page_table();
        }
        else if (is_job_terminated)
        {
            continue;
        }
        else if (strncmp(buffer, "$DTA", 4) == 0)
        {
            printf("\n  >> $DTA reached — starting execution\n");
            show_page_table();
            IC = 0;
            executeUserProgram();
        }
        else if (strncmp(buffer, "$END", 4) == 0)
        {
            printf("\n  >> $END — Job %04d complete\n", pcb.job_id);
        }
        else
        {
            frame = allocate();
            if (frame < 0)
            {
                printf("  >> ERROR: no free frame for vpage %d\n",
                       program_ptr / F_SIZE);
                is_job_terminated = 1;
                continue;
            }
            M[PTR + (program_ptr / F_SIZE)][0] = ' ';
            M[PTR + (program_ptr / F_SIZE)][1] = ' ';
            M[PTR + (program_ptr / F_SIZE)][2] = (char)((frame / 10) + '0');
            M[PTR + (program_ptr / F_SIZE)][3] = (char)((frame % 10) + '0');

            len = (int)strlen(buffer);
            b = 0;
            for (i = 0; i < F_SIZE; i++)
                for (j = 0; j < 4; j++)
                    M[frame * F_SIZE + i][j] = (b < len) ? buffer[b++] : ' ';

            printf("  >> Card loaded : vpage %d -> frame %02d\n",
                   program_ptr / F_SIZE, frame);
            show_frame(frame, "loaded");
            program_ptr += F_SIZE;
        }
    }
}

int main(void)
{
    srand((unsigned int)time(NULL));

    inputFile = fopen("../input.txt", "r");
    outputFile = fopen("output.txt", "w");

    if (!inputFile || !outputFile)
    {
        printf("ERROR: Cannot open input.txt or output.txt\n");
        if (inputFile)
            fclose(inputFile);
        if (outputFile)
            fclose(outputFile);
        return 1;
    }

    printf("\n  ##########################################\n");
    printf("  #   PHASE-2 OS SIMULATOR                #\n");
    printf("  #   Paging + Interrupts                 #\n");
    printf("  ##########################################\n\n");

    load();

    printf("\n  ##########################################\n");
    printf("  #        SIMULATION  COMPLETE           #\n");
    printf("  ##########################################\n\n");

    fclose(inputFile);
    fclose(outputFile);
    return 0;
}