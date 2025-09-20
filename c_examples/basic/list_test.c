#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>

#include <scryer_prolog.h>

void print_list_elements(scryer_Term **list_elements, size_t len) {
    printf("[");
    for (size_t i = 0; i < len; i++) {
        scryer_TermKind elem_kind = scryer_term_kind(list_elements[i]);
        
        if (elem_kind == SCRYER_TERM_KIND_INTEGER) {
            char *value_str = NULL;
            if (scryer_term_unwrap_integer(list_elements[i], &value_str) == SCRYER_ERROR_SUCCESS) {
                printf("%s", value_str);
                scryer_string_drop(value_str);
            }
        } else if (elem_kind == SCRYER_TERM_KIND_ATOM) {
            char *value_str = NULL;
            if (scryer_term_unwrap_atom(list_elements[i], &value_str) == SCRYER_ERROR_SUCCESS) {
                printf("%s", value_str);
                scryer_string_drop(value_str);
            }
        } else if (elem_kind == SCRYER_TERM_KIND_STRING) {
            char *value_str = NULL;
            if (scryer_term_unwrap_string(list_elements[i], &value_str) == SCRYER_ERROR_SUCCESS) {
                printf("\"%s\"", value_str);
                scryer_string_drop(value_str);
            }
        } else if (elem_kind == SCRYER_TERM_KIND_FLOAT) {
            double value;
            if (scryer_term_unwrap_float(list_elements[i], &value) == SCRYER_ERROR_SUCCESS) {
                printf("%f", value);
            }
        } else if (elem_kind == SCRYER_TERM_KIND_LIST) {
            scryer_Term **nested_elements = NULL;
            size_t nested_len = 0;
            if (scryer_term_unwrap_list(list_elements[i], &nested_elements, &nested_len) == SCRYER_ERROR_SUCCESS) {
                print_list_elements(nested_elements, nested_len);
                for (size_t j = 0; j < nested_len; j++) {
                    scryer_term_drop(nested_elements[j]);
                }
                scryer_list_drop(nested_elements, nested_len);
            }
        } else {
            printf("<unknown>");
        }
        
        if (i < len - 1) printf(", ");
    }
    printf("]");
}

int main() {
    scryer_Error error;

    char *program =
    "simple_list([1, 2, 3]).\n"
    "mixed_list([hello, 42, 3.14, \"world\"]).\n"
    "empty_list([]).\n"
    "nested_list([[1, 2], [a, b], []]).\n"
    "list_with_var([X, 100, Y]) :- X = first, Y = last.\n"
    "append_test(L1, L2, L3) :- L1 = [1, 2], L2 = [3, 4], append(L1, L2, L3).\n";

    scryer_MachineBuilder *machine_builder = scryer_machine_builder_new();
    scryer_Machine *machine = scryer_machine_builder_build(machine_builder);
    printf("Created the machine\n");

    error = scryer_machine_consult_module_string(machine, "test_module", program);
    if (error != SCRYER_ERROR_SUCCESS) {
        printf("Failed to consult module\n");
        exit(1);
    }
    printf("Consulted the module\n");

    printf("\n=== Test 1: Simple integer list ===\n");
    
    scryer_QueryState *query_state = NULL;
    error = scryer_machine_run_query(machine, "simple_list(L).", &query_state);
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
                    printf("  Found %zu variable(s):\n", args_len);
                    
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
                                    printf("    %s = ", var_name);
                                    
                                    scryer_TermKind value_kind = scryer_term_kind(eq_args[1]);
                                    if (value_kind == SCRYER_TERM_KIND_LIST) {
                                        scryer_Term **list_elements = NULL;
                                        size_t list_len = 0;
                                        error = scryer_term_unwrap_list(eq_args[1], &list_elements, &list_len);
                                        if (error == SCRYER_ERROR_SUCCESS) {
                                            print_list_elements(list_elements, list_len);
                                            printf(" (list with %zu elements)\n", list_len);
                                            
                                            for (size_t j = 0; j < list_len; j++) {
                                                scryer_term_drop(list_elements[j]);
                                            }
                                            scryer_list_drop(list_elements, list_len);
                                        }
                                    } else {
                                        printf("<not a list>\n");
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

    printf("\n=== Test 2: Mixed type list ===\n");
    
    error = scryer_machine_run_query(machine, "mixed_list(L).", &query_state);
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
                if (error == SCRYER_ERROR_SUCCESS && args_len > 0) {
                    if (scryer_term_kind(args[0]) == SCRYER_TERM_KIND_COMPOUND) {
                        char *eq_functor = NULL;
                        scryer_Term **eq_args = NULL;
                        size_t eq_args_len = 0;
                        
                        error = scryer_term_unwrap_compound(args[0], &eq_functor, &eq_args, &eq_args_len);
                        if (error == SCRYER_ERROR_SUCCESS && eq_args_len == 2) {
                            char *var_name = NULL;
                            error = scryer_term_unwrap_atom(eq_args[0], &var_name);
                            if (error == SCRYER_ERROR_SUCCESS) {
                                printf("    %s = ", var_name);
                                
                                if (scryer_term_kind(eq_args[1]) == SCRYER_TERM_KIND_LIST) {
                                    scryer_Term **list_elements = NULL;
                                    size_t list_len = 0;
                                    error = scryer_term_unwrap_list(eq_args[1], &list_elements, &list_len);
                                    if (error == SCRYER_ERROR_SUCCESS) {
                                        print_list_elements(list_elements, list_len);
                                        printf(" (mixed types, %zu elements)\n", list_len);
                                        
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
                    
                    for (size_t i = 0; i < args_len; i++) {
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

    printf("\n=== Test 3: Empty list ===\n");
    
    error = scryer_machine_run_query(machine, "empty_list(L).", &query_state);
    if (error != SCRYER_ERROR_SUCCESS) exit(1);

    error = scryer_query_state_next_answer(query_state, &leaf_answer);
    if (error != SCRYER_ERROR_SUCCESS) exit(1);

    if (leaf_answer != NULL) {
        printf("    Empty list test: Found solution\n");
        scryer_leaf_answer_drop(leaf_answer);
    }
    scryer_query_state_drop(query_state);

    printf("\n=== Test 4: Multi-variable with lists ===\n");
    
    error = scryer_machine_run_query(machine, "list_with_var(L).", &query_state);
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
                    printf("    Multi-variable query with lists (%zu variables):\n", args_len);
                    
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
                                    
                                    scryer_TermKind value_kind = scryer_term_kind(eq_args[1]);
                                    if (value_kind == SCRYER_TERM_KIND_LIST) {
                                        scryer_Term **list_elements = NULL;
                                        size_t list_len = 0;
                                        error = scryer_term_unwrap_list(eq_args[1], &list_elements, &list_len);
                                        if (error == SCRYER_ERROR_SUCCESS) {
                                            print_list_elements(list_elements, list_len);
                                            printf(" (list)\n");
                                            
                                            for (size_t j = 0; j < list_len; j++) {
                                                scryer_term_drop(list_elements[j]);
                                            }
                                            scryer_list_drop(list_elements, list_len);
                                        }
                                    } else if (value_kind == SCRYER_TERM_KIND_ATOM) {
                                        char *value_str = NULL;
                                        error = scryer_term_unwrap_atom(eq_args[1], &value_str);
                                        if (error == SCRYER_ERROR_SUCCESS) {
                                            printf("%s (atom)\n", value_str);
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
    printf("\nAll list tests completed successfully!\n");
    return 0;
}