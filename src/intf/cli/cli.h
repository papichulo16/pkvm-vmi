#ifndef CLI_H
#define CLI_H

void cli_print_tag(void);

// returns 1 when the user asked to exit
int cli_run_line(const char *line);

// each side brings its own: page holds the address going in, the result coming out
long cli_exec_cmd(int cmd, void *page);

#endif
