#include <stdio.h>
#include <stdlib.h>
#include "libzatar/include/pool.h"
#include "libzatar/include/priority-queue.h"
#include "libzatar/include/io.h"
#include "libzatar/include/string.h"
#include "libzatar/include/time.h"
#include "libzatar/include/flat-pool.h"

typedef struct {
    char *word;
    size_t edit_distance;
} Word_Suggestion;

Word_Suggestion *make_word_suggestion(Z_Pool *pool, Z_String_View word, size_t edit_distance)
{
    Word_Suggestion *suggestion = z_pool_malloc(pool, sizeof(Word_Suggestion));
    suggestion->word = z_str_new_from_sv(pool, word).ptr;
    suggestion->edit_distance = edit_distance;

    return suggestion;
}

void free_word_suggesiton(Z_Pool *pool, Word_Suggestion *suggestion)
{
    if (suggestion == NULL) {
        return;
    }

    z_pool_free(pool, suggestion->word);
    z_pool_free(pool, suggestion);
}

int compare_word_suggestion(const void *a, const void *b)
{
    const Word_Suggestion *x = a;
    const Word_Suggestion *y = b;

    return x->edit_distance - y->edit_distance;
}

Z_String get_word_from_user(Z_Pool *pool)
{
    Z_String word = z_str_new(pool, "");
    printf("Enter a word: ");
    z_file_read_line(stdin, &word);
    z_str_trim(&word);

    return word;
}

Z_Priority_Queue find_similar_words(Z_Pool *pool, Z_String_View word, size_t size)
{
    const char *path = "top-english-words.txt";

    FILE *fp = fopen(path, "r");

    if (!fp) {
        z_perror_die("'%s' cannot be found", path);
    }

    Z_Priority_Queue queue = z_priority_queue_new_with_max_size(pool, compare_word_suggestion, size);
    Z_String line = z_str_new(pool, "");

    while (z_file_read_line(fp, &line)) {

        size_t edit_distance = z_sv_get_edit_distance(word, z_sv_trim(z_sv(line)));

        if (edit_distance == 0) {
            continue;
        }

        if (z_priority_queue_size(&queue) > 0) {
            Word_Suggestion *curr_max = z_priority_queue_peek_max(&queue);

            if (curr_max->edit_distance <= edit_distance) {
                continue;
            }
        }

        Word_Suggestion *suggestion = make_word_suggestion(pool, z_sv_trim(z_sv(line)), edit_distance);

        Word_Suggestion *old_suggestion = z_priority_queue_push(&queue, suggestion);
        free_word_suggesiton(pool, old_suggestion);
    }

    fclose(fp);

    return queue;
}

int main()
{
    Z_Pool_Auto pool = {0};
    Z_String word = get_word_from_user(&pool);
    Z_Time start = z_time();
    Z_Priority_Queue queue = find_similar_words(&pool, z_sv(word), 10);

    while (z_priority_queue_size(&queue) > 0) {
        Word_Suggestion *suggestion = z_priority_queue_pop_min(&queue);
        printf("%zu %s\n", suggestion->edit_distance, suggestion->word);
    }

    printf("Took %gms\n", z_time_elapsed_mseconds(start));

    return 0;
}
