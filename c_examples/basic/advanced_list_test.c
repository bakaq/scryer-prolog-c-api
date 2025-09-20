#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>

#include <scryer_prolog.h>

int main() {
    scryer_Error error;

    char *program =
    "append([], L, L).\n"
    "append([H|T], L, [H|R]) :- append(T, L, R).\n"
    "list_pair([1, 2], [a, b]).\n"
    "list_pair([3, 4], [c, d]).\n"
    "multi_list_query(L1, L2, L3) :- L1 = [x, y], L2 = [1, 2], append(L1, L2, L3).\n";

    scryer_MachineBuilder *machine_builder = scryer_machine_builder_new();
    scryer_Machine *machine = scryer_machine_builder_build(machine_builder);
    printf("Created the machine\n");

    error = scryer_machine_consult_module_string(machine, "test_module", program);
    if (error != SCRYER_ERROR_SUCCESS) {
        printf("Failed to consult module\n");
        exit(1);
    }
    printf("Consulted the module\n");

    printf("\n=== Advanced Test 1: Multi-variable with different lists ===\n");
    
    scryer_QueryState *query_state = NULL;
    error = scryer_machine_run_query(machine, "list_pair(L1, L2).", &query_state);
    if (error != SCRYER_ERROR_SUCCESS) exit(1);

    int solution_count = 0;
    while (true) {
        scryer_LeafAnswer *leaf_answer = NULL;
        error = scryer_query_state_next_answer(query_state, &leaf_answer);
        if (error != SCRYER_ERROR_SUCCESS) exit(1);

        if (leaf_answer == NULL) break;
        solution_count++;

        printf("  Solution %d:\n", solution_count);
        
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
                    printf("    Variables (%zu):\n", args_len);
                    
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
                                    printf("      %s = ", var_name);
                                    
                                    if (scryer_term_kind(eq_args[1]) == SCRYER_TERM_KIND_LIST) {
                                        scryer_Term **list_elements = NULL;
                                        size_t list_len = 0;
                                        error = scryer_term_unwrap_list(eq_args[1], &list_elements, &list_len);
                                        if (error == SCRYER_ERROR_SUCCESS) {
                                            printf("[");
                                            for (size_t j = 0; j < list_len; j++) {
                                                scryer_TermKind elem_kind = scryer_term_kind(list_elements[j]);
                                                
                                                if (elem_kind == SCRYER_TERM_KIND_INTEGER) {
                                                    char *value_str = NULL;
                                                    if (scryer_term_unwrap_integer(list_elements[j], &value_str) == SCRYER_ERROR_SUCCESS) {
                                                        printf("%s", value_str);
                                                        scryer_string_drop(value_str);
                                                    }
                                                } else if (elem_kind == SCRYER_TERM_KIND_ATOM) {
                                                    char *value_str = NULL;
                                                    if (scryer_term_unwrap_atom(list_elements[j], &value_str) == SCRYER_ERROR_SUCCESS) {
                                                        printf("%s", value_str);
                                                        scryer_string_drop(value_str);
                                                    }
                                                }
                                                
                                                if (j < list_len - 1) printf(", ");
                                            }
                                            printf("] (list)\n");
                                            
                                            for (size_t j = 0; j < list_len; j++) {
                                                scryer_term_drop(list_elements[j]);
                                            }
                                            scryer_list_drop(list_elements, list_len);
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

    printf("\n=== Advanced Test 2: Complex query with append/3 (multi-variable lists) ===\n");
    
    error = scryer_machine_run_query(machine, "multi_list_query(A, B, C).", &query_state);
    if (error != SCRYER_ERROR_SUCCESS) exit(1);

    scryer_LeafAnswer *leaf_answer = NULL;
    error = scryer_query_state_next_answer(query_state, &leaf_answer);
    if (error != SCRYER_ERROR_SUCCESS) exit(1);

    if (leaf_answer != NULL) {
        printf("  Complex append query result:\n");
        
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
                    printf("    Found %zu variables from append operation:\n", args_len);
                    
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
                                    printf("      %s = ", var_name);
                                    
                                    if (scryer_term_kind(eq_args[1]) == SCRYER_TERM_KIND_LIST) {
                                        scryer_Term **list_elements = NULL;
                                        size_t list_len = 0;
                                        error = scryer_term_unwrap_list(eq_args[1], &list_elements, &list_len);
                                        if (error == SCRYER_ERROR_SUCCESS) {
                                            printf("[");
                                            for (size_t j = 0; j < list_len; j++) {
                                                scryer_TermKind elem_kind = scryer_term_kind(list_elements[j]);
                                                
                                                if (elem_kind == SCRYER_TERM_KIND_INTEGER) {
                                                    char *value_str = NULL;
                                                    if (scryer_term_unwrap_integer(list_elements[j], &value_str) == SCRYER_ERROR_SUCCESS) {
                                                        printf("%s", value_str);
                                                        scryer_string_drop(value_str);
                                                    }
                                                } else if (elem_kind == SCRYER_TERM_KIND_ATOM) {
                                                    char *value_str = NULL;
                                                    if (scryer_term_unwrap_atom(list_elements[j], &value_str) == SCRYER_ERROR_SUCCESS) {
                                                        printf("%s", value_str);
                                                        scryer_string_drop(value_str);
                                                    }
                                                }
                                                
                                                if (j < list_len - 1) printf(", ");
                                            }
                                            printf("] (%zu elements)\n", list_len);
                                            
                                            for (size_t j = 0; j < list_len; j++) {
                                                scryer_term_drop(list_elements[j]);
                                            }
                                            scryer_list_drop(list_elements, list_len);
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
    printf("\nAll advanced list tests completed successfully!\n");
    return 0;
}