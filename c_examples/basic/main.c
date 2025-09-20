#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>

#include <scryer_prolog.h>

int main() {
    // For error handling
    scryer_Error error;

    char *program =
    "person(alice, 25, programmer).\n"
    "person(bob, 30, teacher).\n"
    "person(charlie, 28, artist).\n"
    "likes(alice, programming).\n"
    "likes(bob, reading).\n"
    "likes(charlie, painting).\n"
    "relation(X, Y) :- person(X, Age, _), likes(X, Y), Age > 26.\n";

    // Create the machine
    scryer_MachineBuilder *machine_builder = scryer_machine_builder_new();
    scryer_Machine *machine = scryer_machine_builder_build(machine_builder);
    printf("Created the machine\n");

    // Consult a module
    error = scryer_machine_consult_module_string(machine, "test_module", program);
    if (error != SCRYER_ERROR_SUCCESS) exit(1);
    printf("Consulted the module\n");

    printf("\n=== Testing multi-variable query: person(Name, Age, Job) ===\n");

    // Start a query with multiple variables
    scryer_QueryState *query_state = NULL;
    error = scryer_machine_run_query(machine, "person(Name, Age, Job).", &query_state);
    if (error != SCRYER_ERROR_SUCCESS) exit(1);
    printf("Started the multi-variable query\n");

    while (true) {
        // Get the next answer
        scryer_LeafAnswer *leaf_answer = NULL;
        error = scryer_query_state_next_answer(query_state, &leaf_answer);
        if (error != SCRYER_ERROR_SUCCESS) exit(1);

        // NULL indicates that we reached the end of the iterator of answers
        if (leaf_answer == NULL) break;

        printf("Got the leaf answer\n");

        // Get the bindings as a compound term
        scryer_Term *bindings_term = NULL;
        error = scryer_leaf_answer_unwrap_bindings(leaf_answer, &bindings_term);
        if (error != SCRYER_ERROR_SUCCESS) exit(1);
        printf("Got the bindings term\n");

        // Check if it's a compound term
        scryer_TermKind term_kind = scryer_term_kind(bindings_term);
        if (term_kind == SCRYER_TERM_KIND_COMPOUND) {
            printf("Bindings is a compound term\n");

            // Unwrap the compound term to get the functor and arguments
            char *functor = NULL;
            scryer_Term **args = NULL;
            size_t args_len = 0;

            error = scryer_term_unwrap_compound(bindings_term, &functor, &args, &args_len);
            if (error == SCRYER_ERROR_SUCCESS) {
                printf("Functor: %s, Arity: %zu\n", functor, args_len);

                // Iterate through each binding (each arg should be a =/2 term)
                for (size_t i = 0; i < args_len; i++) {
                    scryer_TermKind arg_kind = scryer_term_kind(args[i]);
                    if (arg_kind == SCRYER_TERM_KIND_COMPOUND) {
                        char *eq_functor = NULL;
                        scryer_Term **eq_args = NULL;
                        size_t eq_args_len = 0;

                        error = scryer_term_unwrap_compound(args[i], &eq_functor, &eq_args, &eq_args_len);
                        if (error == SCRYER_ERROR_SUCCESS && eq_args_len == 2) {
                            // First arg should be the variable name (atom)
                            char *var_name = NULL;
                            error = scryer_term_unwrap_atom(eq_args[0], &var_name);
                            if (error == SCRYER_ERROR_SUCCESS) {
                                // Second arg is the value - try different term types
                                scryer_TermKind value_kind = scryer_term_kind(eq_args[1]);

                                if (value_kind == SCRYER_TERM_KIND_INTEGER) {
                                    char *value_str = NULL;
                                    error = scryer_term_unwrap_integer(eq_args[1], &value_str);
                                    if (error == SCRYER_ERROR_SUCCESS) {
                                        printf("  %s = %s (integer)\n", var_name, value_str);
                                        scryer_string_drop(value_str);
                                    }
                                } else if (value_kind == SCRYER_TERM_KIND_ATOM) {
                                    char *value_str = NULL;
                                    error = scryer_term_unwrap_atom(eq_args[1], &value_str);
                                    if (error == SCRYER_ERROR_SUCCESS) {
                                        printf("  %s = %s (atom)\n", var_name, value_str);
                                        scryer_string_drop(value_str);
                                    }
                                } else if (value_kind == SCRYER_TERM_KIND_FLOAT) {
                                    double value;
                                    error = scryer_term_unwrap_float(eq_args[1], &value);
                                    if (error == SCRYER_ERROR_SUCCESS) {
                                        printf("  %s = %f (float)\n", var_name, value);
                                    }
                                } else {
                                    printf("  %s = <unsupported term type>\n", var_name);
                                }
                                scryer_string_drop(var_name);
                            }

                            // Clean up eq_args
                            for (size_t j = 0; j < eq_args_len; j++) {
                                scryer_term_drop(eq_args[j]);
                            }
                            scryer_list_drop(eq_args, eq_args_len);
                            scryer_string_drop(eq_functor);
                        }
                    }
                    scryer_term_drop(args[i]);
                }

                // Clean up args
                scryer_list_drop(args, args_len);
                scryer_string_drop(functor);
            }
        }

        // Frees stuff done in this loop iteration
        scryer_term_drop(bindings_term);
        scryer_leaf_answer_drop(leaf_answer);
        printf("---\n");
    }

    // Frees the query state
    scryer_query_state_drop(query_state);

    printf("\n=== Testing complex query with rule: relation(X, Y) ===\n");

    // Test a more complex query with a rule
    error = scryer_machine_run_query(machine, "relation(X, Y).", &query_state);
    if (error != SCRYER_ERROR_SUCCESS) exit(1);
    printf("Started the complex rule query\n");

    while (true) {
        // Get the next answer
        scryer_LeafAnswer *leaf_answer = NULL;
        error = scryer_query_state_next_answer(query_state, &leaf_answer);
        if (error != SCRYER_ERROR_SUCCESS) exit(1);

        // NULL indicates that we reached the end of the iterator of answers
        if (leaf_answer == NULL) break;

        printf("Got solution:\n");

        // Get the bindings as a compound term
        scryer_Term *bindings_term = NULL;
        error = scryer_leaf_answer_unwrap_bindings(leaf_answer, &bindings_term);
        if (error != SCRYER_ERROR_SUCCESS) exit(1);

        // Check if it's a compound term and display all bindings
        scryer_TermKind term_kind = scryer_term_kind(bindings_term);
        if (term_kind == SCRYER_TERM_KIND_COMPOUND) {
            char *functor = NULL;
            scryer_Term **args = NULL;
            size_t args_len = 0;

            error = scryer_term_unwrap_compound(bindings_term, &functor, &args, &args_len);
            if (error == SCRYER_ERROR_SUCCESS) {
                printf("  Bindings (%s with %zu variables):\n", functor, args_len);

                // Iterate through each binding
                for (size_t i = 0; i < args_len; i++) {
                    scryer_TermKind arg_kind = scryer_term_kind(args[i]);
                    if (arg_kind == SCRYER_TERM_KIND_COMPOUND) {
                        char *eq_functor = NULL;
                        scryer_Term **eq_args = NULL;
                        size_t eq_args_len = 0;

                        error = scryer_term_unwrap_compound(args[i], &eq_functor, &eq_args, &eq_args_len);
                        if (error == SCRYER_ERROR_SUCCESS && eq_args_len == 2) {
                            char *var_name = NULL;
                            error = scryer_term_unwrap_atom(eq_args[0], &var_name);
                            if (error == SCRYER_ERROR_SUCCESS) {
                                char *value_str = NULL;
                                error = scryer_term_unwrap_atom(eq_args[1], &value_str);
                                if (error == SCRYER_ERROR_SUCCESS) {
                                    printf("    %s = %s\n", var_name, value_str);
                                    scryer_string_drop(value_str);
                                }
                                scryer_string_drop(var_name);
                            }

                            // Clean up eq_args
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
        scryer_leaf_answer_drop(leaf_answer);
        printf("---\n");
    }

    // Frees the query state
    scryer_query_state_drop(query_state);

    // Frees the machine
    scryer_machine_drop(machine);
}