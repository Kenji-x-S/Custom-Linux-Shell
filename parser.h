#ifndef PARSER_H
#define PARSER_H

typedef struct Command {
    char **argv;
    int argc;
    char *infile;
    char *outfile;
    int append_out;
    int background;
    struct Command *next;
} Command;

Command *parse_input(char *line);
void free_commands(Command *cmd);

#endif // PARSER_H

//saved
