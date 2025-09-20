#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>

#include <scryer_prolog.h>

int main() {
    scryer_Error error;

    char *program =
    "empty_bindings.\n"
    "single_var(hello).\n"
    "mixed_types(42, 3.14, atom, \"string\").\n";

    scryer_MachineBuilder *machine_builder = scryer_machine_builder_new();
    scryer_Machine *machine = scryer_machine_builder_build(machine_builder);
    printf("Created the machine\n");

    error = scryer_machine_consult_module_string(machine, "test_module", program);
    if (error != SCRYER_ERROR_SUCCESS) exit(1);
    printf("Consulted the module\n");

    printf("\n=== Edge Case 1: Query with no variables ===\n");
    
    scryer_QueryState *query_state = NULL;
    error = scryer_machine_run_query(machine, "empty_bindings.", &query_state);
    if (error != SCRYER_ERROR_SUCCESS) exit(1);

    scryer_LeafAnswer *leaf_answer = NULL;
    error = scryer_query_state_next_answer(query_state, &leaf_answer);
    if (error != SCRYER_ERROR_SUCCESS) exit(1);

    if (leaf_answer != NULL) {
        scryer_Term *bindings_term = NULL;
        error = scryer_leaf_answer_unwrap_bindings(leaf_answer, &bindings_term);
        if (error == SCRYER_ERROR_SUCCESS) {
            scryer_TermKind term_kind = scryer_term_kind(bindings_term);
            if (term_kind == SCRYER_TERM_KIND_COMPOUND) {
                char *functor = NULL;
                scryer_Term **args = NULL;
                size_t args_len = 0;
                
                error = scryer_term_unwrap_compound(bindings_term, &functor, &args, &args_len);
                if (error == SCRYER_ERROR_SUCCESS) {
                    printf("  Empty bindings: %s with %zu variables\n", functor, args_len);
                    scryer_list_drop(args, args_len);
                    scryer_string_drop(functor);
                }
            }
            scryer_term_drop(bindings_term);
        }
        scryer_leaf_answer_drop(leaf_answer);
    }
    scryer_query_state_drop(query_state);

    printf("\n=== Edge Case 2: Mixed term types ===\n");
    
    error = scryer_machine_run_query(machine, "mixed_types(I, F, A, S).", &query_state);
    if (error != SCRYER_ERROR_SUCCESS) exit(1);

    error = scryer_query_state_next_answer(query_state, &leaf_answer);
    if (error != SCRYER_ERROR_SUCCESS) exit(1);

    if (leaf_answer != NULL) {
        scryer_Term *bindings_term = NULL;
        error = scryer_leaf_answer_unwrap_bindings(leaf_answer, &bindings_term);
        if (error == SCRYER_ERROR_SUCCESS) {
            scryer_TermKind term_kind = scryer_term_kind(bindings_term);
            if (term_kind == SCRYER_TERM_KIND_COMPOUND) {
                char *functor = NULL;
                scryer_Term **args = NULL;
                size_t args_len = 0;
                
                error = scryer_term_unwrap_compound(bindings_term, &functor, &args, &args_len);
                if (error == SCRYER_ERROR_SUCCESS) {
                    printf("  Mixed types (%s with %zu variables):\n", functor, args_len);
                    
                    for (size_t i = 0; i < args_len; i++) {
                        if (scryer_term_kind(args[i]) == SCRYER_TERM_KIND_COMPOUND) {
                            char *eq_functor = NULL;
                            scryer_Term **eq_args = NULL;
                            size_t eq_args_len = 0;
                            
                            error = scryer_term_unwrap_compound(args[i], &eq_functor, &eq_args, &eq_args_len);
                            if (error == SCRYER_ERROR_SUCCESS && eq_args_len == 2) {
                                char *var_name = NULL;
                                error = scryer_term_unwrap_atom(eq_args[0], &var_name);
                                if (error == SCRYER_ERROR_SUCCESS) {
                                    scryer_TermKind value_kind = scryer_term_kind(eq_args[1]);
                                    
                                    if (value_kind == SCRYER_TERM_KIND_INTEGER) {
                                        char *value_str = NULL;
                                        error = scryer_term_unwrap_integer(eq_args[1], &value_str);
                                        if (error == SCRYER_ERROR_SUCCESS) {
                                            printf("    %s = %s (integer)\n", var_name, value_str);
                                            scryer_string_drop(value_str);
                                        }
                                    } else if (value_kind == SCRYER_TERM_KIND_FLOAT) {
                                        double value;
                                        error = scryer_term_unwrap_float(eq_args[1], &value);
                                        if (error == SCRYER_ERROR_SUCCESS) {
                                            printf("    %s = %f (float)\n", var_name, value);
                                        }
                                    } else if (value_kind == SCRYER_TERM_KIND_ATOM) {
                                        char *value_str = NULL;
                                        error = scryer_term_unwrap_atom(eq_args[1], &value_str);
                                        if (error == SCRYER_ERROR_SUCCESS) {
                                            printf("    %s = %s (atom)\n", var_name, value_str);
                                            scryer_string_drop(value_str);
                                        }
                                    } else if (value_kind == SCRYER_TERM_KIND_STRING) {
                                        char *value_str = NULL;
                                        error = scryer_term_unwrap_string(eq_args[1], &value_str);
                                        if (error == SCRYER_ERROR_SUCCESS) {
                                            printf("    %s = \"%s\" (string)\n", var_name, value_str);
                                            scryer_string_drop(value_str);
                                        }
                                    }
                                    scryer_string_drop(var_name);
                                }
                                
                                for (size_t j = 0; j < eq_args_len; j++) {
                                    scryer_term_drop(eq_args[j]);
                                }
                                scryer_list_drop(eq_args, eq_args_len);
                                scryer_string_drop(eq_functor);
                            }
                        }
                        scryer_term_drop(args[i]);
                    }
                    
                    scryer_list_drop(args, args_len);
                    scryer_string_drop(functor);
                }
            }
            scryer_term_drop(bindings_term);
        }
        scryer_leaf_answer_drop(leaf_answer);
    }
    scryer_query_state_drop(query_state);

    scryer_machine_drop(machine);
    printf("\nAll edge case tests completed successfully!\n");
    return 0;
}