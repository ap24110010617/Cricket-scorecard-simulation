#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#define MAX_OVERS 50
#define BALLS_PER_OVER 6

const char TEAM_FILE[] = "teams.txt";
const char SUMMARY_FILE[] = "match_summary.txt";

static void safe_strncpy(char *dst, const char *src, size_t dst_size) {
    if (dst_size == 0) return;
    strncpy(dst, src, dst_size - 1);
    dst[dst_size - 1] = '\0';
}

int simulate_innings(const char *team_name, int totalOvers,
                     int runs[MAX_OVERS][BALLS_PER_OVER],
                     int wicket[MAX_OVERS][BALLS_PER_OVER],
                     int *out_totalRuns, int *out_totalWickets,
                     int *out_fours, int *out_sixes,
                     int target) {
    int inningsOver = 0;
    int totalRuns = 0;
    int totalWickets = 0;
    int totalBalls = 0;
    int fours = 0, sixes = 0;

    {
        int o, b;
        for (o = 0; o < totalOvers; o++) {
            for (b = 0; b < BALLS_PER_OVER; b++) {
                runs[o][b] = 0;
                wicket[o][b] = 0;
            }
        }
    }

    printf("\n=== %s - Innings Start ===\n", team_name);
    {
        int o;
        for (o = 0; o < totalOvers && !inningsOver; o++) {
            printf("\n--- Over %d ---\n", o + 1);
            {
                int b;
                for (b = 0; b < BALLS_PER_OVER; b++) {
                    int x;
                    printf("Enter runs for %s over %d ball %d (0-6, -1 = wicket): ",
                           team_name, o + 1, b + 1);
                    if (scanf("%d", &x) != 1) {
                        int ch;
                        while ((ch = getchar()) != '\n' && ch != EOF) { }
                        printf("Invalid input detected; counting as dot ball.\n");
                        x = 0;
                    }

                    if (x == -1) {
                        wicket[o][b] = 1;
                        runs[o][b] = 0;
                        totalWickets++;
                        totalBalls++;
                        printf("Wicket!\n");
                    } else if (x >= 0 && x <= 6) {
                        runs[o][b] = x;
                        wicket[o][b] = 0;
                        totalRuns += x;
                        totalBalls++;
                        if (x == 4) fours++;
                        if (x == 6) sixes++;
                    } else {
                        printf("Invalid value; counting as dot ball.\n");
                        runs[o][b] = 0;
                        wicket[o][b] = 0;
                        totalBalls++;
                    }

                    if (target > 0 && totalRuns > target) {
                        printf("%s has chased down the target!\n", team_name);
                        inningsOver = 1;
                        break;
                    }

                    if (totalWickets == 10) {
                        printf("All out!\n");
                        inningsOver = 1;
                        break;
                    }
                }
            }
        }
    }

    *out_totalRuns = totalRuns;
    *out_totalWickets = totalWickets;
    *out_fours = fours;
    *out_sixes = sixes;
    return totalBalls;
}

void compute_best_over(int totalOvers, int totalBalls,
                       int runs[MAX_OVERS][BALLS_PER_OVER],
                       int *bestOverIndex, int *bestOverRuns) {
    *bestOverIndex = -1;
    *bestOverRuns = -1;
    {
        int o;
        for (o = 0; o < totalOvers; o++) {
            int overStartBall = o * BALLS_PER_OVER;
            if (overStartBall >= totalBalls) break;
            {
                int b;
                int overRuns = 0;
                for (b = 0; b < BALLS_PER_OVER; b++) {
                    int ballIndex = o * BALLS_PER_OVER + b;
                    if (ballIndex >= totalBalls) break;
                    overRuns += runs[o][b];
                }
                if (overRuns > *bestOverRuns) {
                    *bestOverRuns = overRuns;
                    *bestOverIndex = o;
                }
            }
        }
    }
}

void print_innings_summary_stdout(const char *team_name, int totalOvers, int totalBalls,
                           int runs[MAX_OVERS][BALLS_PER_OVER],
                           int wicket[MAX_OVERS][BALLS_PER_OVER],
                           int totalRuns, int totalWickets, int fours, int sixes) {
    int completedOvers = totalBalls / BALLS_PER_OVER;
    int remainingBalls = totalBalls % BALLS_PER_OVER;
    double oversFloat = completedOvers + remainingBalls / 6.0;
    double runRate = oversFloat > 0.0 ? (double)totalRuns / oversFloat : 0.0;

    {
        int bestOverIndex, bestOverRuns;
        compute_best_over(totalOvers, totalBalls, runs, &bestOverIndex, &bestOverRuns);

        printf("\n===== %s INNINGS SUMMARY =====\n", team_name);
        printf("Total: %d/%d in %d.%d overs\n", totalRuns, totalWickets, completedOvers, remainingBalls);
        printf("Run rate: %.2f\n", runRate);
        printf("Fours: %d\n", fours);
        printf("Sixes: %d\n", sixes);
        if (bestOverIndex >= 0) {
            printf("Best over: Over %d with %d runs\n", bestOverIndex + 1, bestOverRuns);
        }

        printf("\n--- Over-by-over details for %s ---\n", team_name);
        {
            int o;
            for (o = 0; o < totalOvers; o++) {
                int overStartBall = o * BALLS_PER_OVER;
                if (overStartBall >= totalBalls) break;

                printf("Over %2d: ", o + 1);
                {
                    int b;
                    int overRuns = 0;
                    int overWickets = 0;
                    for (b = 0; b < BALLS_PER_OVER; b++) {
                        int ballIndex = o * BALLS_PER_OVER + b;
                        if (ballIndex >= totalBalls) break;
                        if (wicket[o][b]) {
                            printf(" W");
                            overWickets++;
                        } else {
                            printf(" %d", runs[o][b]);
                            overRuns += runs[o][b];
                        }
                    }
                    printf("   | Runs: %2d  Wkts: %d\n", overRuns, overWickets);
                }
            }
        }
    }
}

void write_innings_summary_file(FILE *f, const char *team_name, int totalOvers, int totalBalls,
                               int runs[MAX_OVERS][BALLS_PER_OVER],
                               int wicket[MAX_OVERS][BALLS_PER_OVER],
                               int totalRuns, int totalWickets, int fours, int sixes) {
    int completedOvers = totalBalls / BALLS_PER_OVER;
    int remainingBalls = totalBalls % BALLS_PER_OVER;
    double oversFloat = completedOvers + remainingBalls / 6.0;
    double runRate = oversFloat > 0.0 ? (double)totalRuns / oversFloat : 0.0;

    {
        int bestOverIndex, bestOverRuns;
        compute_best_over(totalOvers, totalBalls, runs, &bestOverIndex, &bestOverRuns);

        fprintf(f, "\n===== %s INNINGS SUMMARY =====\n", team_name);
        fprintf(f, "Total: %d/%d in %d.%d overs\n", totalRuns, totalWickets, completedOvers, remainingBalls);
        fprintf(f, "Run rate: %.2f\n", runRate);
        fprintf(f, "Fours: %d\n", fours);
        fprintf(f, "Sixes: %d\n", sixes);
        if (bestOverIndex >= 0) {
            fprintf(f, "Best over: Over %d with %d runs\n", bestOverIndex + 1, bestOverRuns);
        }

        fprintf(f, "\n--- Over-by-over details for %s ---\n", team_name);
        {
            int o;
            for (o = 0; o < totalOvers; o++) {
                int overStartBall = o * BALLS_PER_OVER;
                if (overStartBall >= totalBalls) break;

                fprintf(f, "Over %2d: ", o + 1);
                {
                    int b;
                    int overRuns = 0;
                    int overWickets = 0;
                    for (b = 0; b < BALLS_PER_OVER; b++) {
                        int ballIndex = o * BALLS_PER_OVER + b;
                        if (ballIndex >= totalBalls) break;
                        if (wicket[o][b]) {
                            fprintf(f, " W");
                            overWickets++;
                        } else {
                            fprintf(f, " %d", runs[o][b]);
                            overRuns += runs[o][b];
                        }
                    }
                    fprintf(f, "   | Runs: %2d  Wkts: %d\n", overRuns, overWickets);
                }
            }
        }
    }
}

int main(void) {
    int totalOvers;
    int runs1[MAX_OVERS][BALLS_PER_OVER];
    int wicket1[MAX_OVERS][BALLS_PER_OVER];
    int runs2[MAX_OVERS][BALLS_PER_OVER];
    int wicket2[MAX_OVERS][BALLS_PER_OVER];

    char team1[64] = "Team 1";
    char team2[64] = "Team 2";

    printf("=== CRICKET SCOREBOARD SIMULATION (2 INNINGS) ===\n");
    printf("Enter number of overs per innings (max %d): ", MAX_OVERS);
    if (scanf("%d", &totalOvers) != 1) {
        printf("Invalid input.\n");
        return 1;
    }
    if (totalOvers < 1 || totalOvers > MAX_OVERS) {
        printf("Invalid overs.\n");
        return 1;
    }

    {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) { }
    }

    {
        FILE *tf = fopen(TEAM_FILE, "r");
        if (tf) {
            char line[256];
            if (fgets(line, sizeof(line), tf)) {
                size_t len = strlen(line);
                if (len > 0 && line[len - 1] == '\n') line[len - 1] = '\0';
                if (line[0] != '\0') safe_strncpy(team1, line, sizeof(team1));
            }
            if (fgets(line, sizeof(line), tf)) {
                size_t len = strlen(line);
                if (len > 0 && line[len - 1] == '\n') line[len - 1] = '\0';
                if (line[0] != '\0') safe_strncpy(team2, line, sizeof(team2));
            }
            fclose(tf);
            printf("Loaded team names from \"%s\": \"%s\" vs \"%s\"\n", TEAM_FILE, team1, team2);
        } else {
            char buf[256];

            printf("Enter name for Team 1 (or press Enter to keep default '%s'): ", team1);
            if (fgets(buf, sizeof(buf), stdin)) {
                size_t len = strlen(buf);
                if (len > 0 && buf[len - 1] == '\n') buf[len - 1] = '\0';
                if (buf[0] != '\0') safe_strncpy(team1, buf, sizeof(team1));
            }

            printf("Enter name for Team 2 (or press Enter to keep default '%s'): ", team2);
            if (fgets(buf, sizeof(buf), stdin)) {
                size_t len = strlen(buf);
                if (len > 0 && buf[len - 1] == '\n') buf[len - 1] = '\0';
                if (buf[0] != '\0') safe_strncpy(team2, buf, sizeof(team2));
            }

            printf("Would you like to save these team names to \"%s\"? (y/N): ", TEAM_FILE);
            {
                char resp[16];
                if (fgets(resp, sizeof(resp), stdin)) {
                    if (resp[0] == 'y' || resp[0] == 'Y') {
                        FILE *wf = fopen(TEAM_FILE, "w");
                        if (wf) {
                            fprintf(wf, "%s\n%s\n", team1, team2);
                            fclose(wf);
                            printf("Saved team names to \"%s\"\n", TEAM_FILE);
                        } else {
                            perror("Failed to open teams file for writing");
                        }
                    }
                }
            }
        }
    }

    {
        int t1_runs = 0, t1_wkts = 0, t1_fours = 0, t1_sixes = 0;
        int t2_runs = 0, t2_wkts = 0, t2_fours = 0, t2_sixes = 0;
        int t1_balls = 0, t2_balls = 0;

        t1_balls = simulate_innings(team1, totalOvers, runs1, wicket1,
                                    &t1_runs, &t1_wkts, &t1_fours, &t1_sixes, 0);

        print_innings_summary_stdout(team1, totalOvers, t1_balls, runs1, wicket1, t1_runs, t1_wkts, t1_fours, t1_sixes);

        {
            int target = t1_runs;
            printf("\nTarget for %s: %d (to win, score %d)\n", team2, target, target + 1);

            t2_balls = simulate_innings(team2, totalOvers, runs2, wicket2,
                                        &t2_runs, &t2_wkts, &t2_fours, &t2_sixes, target);

            print_innings_summary_stdout(team2, totalOvers, t2_balls, runs2, wicket2, t2_runs, t2_wkts, t2_fours, t2_sixes);

            printf("\n===== MATCH RESULT =====\n");
            if (t2_runs > t1_runs) {
                int wickets_left = 10 - t2_wkts;
                printf("%s won by %d wicket%s!\n", team2, wickets_left, (wickets_left == 1) ? "" : "s");
            } else if (t2_runs < t1_runs) {
                int run_margin = t1_runs - t2_runs;
                printf("%s won by %d run%s!\n", team1, run_margin, (run_margin == 1) ? "" : "s");
            } else {
                printf("The match is a tie: %s %d - %d %s\n", team1, t1_runs, t2_runs, team2);
            }

            {
                FILE *sf = fopen(SUMMARY_FILE, "w");
                if (!sf) {
                    perror("Failed to open summary file for writing");
                    printf("Simulation complete (no summary file written).\n");
                    return 0;
                }

                fprintf(sf, "CRICKET MATCH SUMMARY\n");
                fprintf(sf, "Teams: %s vs %s\n", team1, team2);
                fprintf(sf, "Overs per innings: %d\n", totalOvers);
                fprintf(sf, "\n--- INNINGS 1 (%s) ---\n", team1);
                write_innings_summary_file(sf, team1, totalOvers, t1_balls, runs1, wicket1, t1_runs, t1_wkts, t1_fours, t1_sixes);

                fprintf(sf, "\n--- INNINGS 2 (%s) ---\n", team2);
                write_innings_summary_file(sf, team2, totalOvers, t2_balls, runs2, wicket2, t2_runs, t2_wkts, t2_fours, t2_sixes);

                fprintf(sf, "\n--- MATCH RESULT ---\n");
                if (t2_runs > t1_runs) {
                    int wickets_left = 10 - t2_wkts;
                    fprintf(sf, "%s won by %d wicket%s!\n", team2, wickets_left, (wickets_left == 1) ? "" : "s");
                } else if (t2_runs < t1_runs) {
                    int run_margin = t1_runs - t2_runs;
                    fprintf(sf, "%s won by %d run%s!\n", team1, run_margin, (run_margin == 1) ? "" : "s");
                } else {
                    fprintf(sf, "The match is a tie: %s %d - %d %s\n", team1, t1_runs, t2_runs, team2);
                }

                fclose(sf);
                printf("\nSimulation complete. Detailed summary written to \"%s\"\n", SUMMARY_FILE);
            }
        }
    }

    return 0;
}

