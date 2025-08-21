#include <stdlib.h>
#include <stdbool.h>

#include "parsing.h"
#include "parser.h"
#include "command.h"

static scommand parse_scommand(Parser p) {
    scommand cmd = scommand_new();
    bool error = false;
    arg_kind_t arg_type;
    char *arg = NULL;
    
    /* Consumir espacios en blanco */
    parser_skip_blanks(p);
    
    /* Parsear argumentos hasta encontrar un pipe, background, o fin de línea */
    while (!parser_at_eof(p) && !error) {
        arg = parser_next_argument(p, &arg_type);
        
        if (arg == NULL) {
            break;
        }
        
        switch (arg_type) {
            case ARG_NORMAL:
                /* Agregar comando o argumento */
                scommand_push_back(cmd, arg);
                break;
                
            case ARG_INPUT:
                /* Establecer  entrada */
                scommand_set_redir_in(cmd, arg);
                break;
                
            case ARG_OUTPUT:
                /*Establecer salida */
                scommand_set_redir_out(cmd, arg);
                break;
                
            default:
                /* Tipo de argumento desconocido, error */
                free(arg);
                error = true;
                break;
        }
        
        /* Consumir espacios después del argumento */
        parser_skip_blanks(p);
    }
    
    /* Verificar que el comando no esté vacío */
    if (scommand_is_empty(cmd)) {
        error = true;
    }

    /* Liberar recursos en caso de error */
    if (error) {
        cmd = scommand_destroy(cmd);
        return NULL;
    }
    
    return cmd;
}


pipeline parse_pipeline(Parser p) {
    pipeline result = pipeline_new();
    scommand cmd = NULL;
    bool error = false, another_pipe=true;
    bool is_background= false ;
    cmd = parse_scommand(p);
    error = (cmd==NULL); 

    if (!error) {
        pipeline_push_back(result, cmd);
        cmd = NULL; 
    }

    while (another_pipe && !error) {
        parser_op_pipe(p, &another_pipe );
        if (another_pipe){
            cmd = parse_scommand(p);
            if (cmd ==NULL){
                error = true ;
            }
            pipeline_push_back(result, cmd);
        }
    }
    /* Opcionalmente un OP_BACKGROUND al final */
        if (!error) {
            parser_op_background(p , &is_background);
            pipeline_set_wait (result, !is_background); 
            // este pipeline debe esperar si no hay & 
        } 
    /*Manejo de espacios vacios y basura */
    parser_skip_blanks(p);
    parser_garbage(p, &error);
    /* Manejo de errores */
    if (error) {
        result = pipeline_destroy(result);
    }

    return result;

}

