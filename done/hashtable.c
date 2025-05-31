#include "hashtable.h"
#include "error.h"
#include "config.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <stdint.h>
#ifndef SIZE_MAX
#define SIZE_MAX ((size_t)-1)
#endif // In case SIZE_MAX is not well imported

// Define bucket_t struct
typedef struct bucket
{
    kv_pair_t* pair;
    struct bucket* next;
} bucket_t;

/**
 * @brief Allocates and initializes a bucket to store the given key-value pair.
 *
 * @param key The key to store.
 * @param value The associated value.
 * @return A pointer to the new bucket, or NULL on failure.
 */
bucket_t* create_bucket(dkvs_const_key_t key, dkvs_const_value_t value);

Htable_t* Htable_construct(size_t size) {

    // Allocate an Htable_t
    Htable_t* table = malloc(sizeof(Htable_t));
    if (table != NULL)
    {   
        // Allocate space for the list of buckets pointers
        bucket_t** buckets = calloc(size, sizeof(bucket_t*));
        
        if (buckets == NULL) {
            // Allocation failed, we free
            free(table);
            return NULL;
        }
        // Set the size
        table->size = size;
        // Set the dynamic array of buckets
        table->buckets = buckets;
    }
    return table;  
}

void Htable_free(Htable_t** p_table){
    // Validate input arguments
    if (p_table == NULL || *p_table == NULL) {
        return;
    }
    
    // Free the content of the hashtable
    Htable_free_content(*p_table);
    // Free the table struct itself
    free(*p_table);
    // Set its pointer to NULL
    *p_table = NULL;
}

void Htable_free_content(Htable_t* table){

    // Validate the input argument
    if (table == NULL) {
        return;
    }
    // For each bucket index, walk the linked list and free everything
    for (size_t i = 0; i < table->size; i++) {

        // Free all buckets in the linked list of buckets
        bucket_t* current = table->buckets[i];
        while (current != NULL) {
            kv_pair_free(current->pair);
            bucket_t* next = current->next;
            free(current);
            current = next;
        }
    }

    // Free the dynamic array of bucket pointer
    free(table->buckets);
}


void kv_pair_free(kv_pair_t* kv){
    if (kv == NULL)
    {
        return;
    }
    // Free the key
    free(kv->key);
    // Free the value
    free(kv->value);
    // Free the kv_pair struct
    free(kv);
}

int Htable_add_value(Htable_t* table, dkvs_const_key_t key, dkvs_const_value_t value) {

    //==================== ARGUMENT CHECK ====================//
        // Argument not null requirement
        M_REQUIRE_NON_NULL(table);
        M_REQUIRE_NON_NULL(value);
    
    //==================== UTIL ====================//
        // length of the value
        size_t value_len = strlen(value) + 1;
        
    //==================== HASH INDEX ====================//
        // find the insertion index with hash function
        size_t idx = hash_function(key, table->size);
        if (idx == SIZE_MAX){
            // hash function fail by returning SIZE_MAX
            return ERR_INVALID_ARGUMENT;
        }
    
    //==================== KEY EXISTANCE CHECK ====================//
        bucket_t* current_bucket = table->buckets[idx];
        while (current_bucket != NULL) {
            if (strcmp(current_bucket->pair->key, key) == 0) {
                
                // Key already exists, overwrite the value
                free(current_bucket->pair->value);  // Free the old value memory
                current_bucket->pair->value = malloc(value_len);
                if (current_bucket->pair->value == NULL) {
                    return ERR_OUT_OF_MEMORY;
                }
                strncpy(current_bucket->pair->value, value, value_len);
                return ERR_NONE;  // Successfully updated the value
            }
    
            // check the next linked bucket
            current_bucket = current_bucket->next;
        }
    
    //==================== NEW BUCKET CREATION ====================//
        bucket_t* new_bucket = create_bucket(key, value);
        if (new_bucket == NULL) {
            return ERR_OUT_OF_MEMORY;
        }
    
    //==================== HASH TABLE UPDATE ====================//
        // new bucket's next points toward the old bucket at idx
        new_bucket->next    = table->buckets[idx];
        // the new bucket is now at the head of the bucket chain at idx
        table->buckets[idx] = new_bucket;
    
        // add operation successful
        return ERR_NONE;
}

dkvs_value_t Htable_get_value(const Htable_t* table, dkvs_const_key_t key){
    if (table == NULL)
    {
        return NULL;
    }

    const size_t hash_key = hash_function(key, table->size);

    bucket_t* current = table->buckets[hash_key];
    while(current != NULL)
    {
        if (!strcmp(current->pair->key, key)) {
            // Return a duplicate so that the caller can free it without affecting internal storage.
            return strdup(current->pair->value);
        }
        current = current->next;
    }
    return NULL;
}

bucket_t* create_bucket(dkvs_const_key_t key, dkvs_const_value_t value){

    //==================== UTIL ====================//
    // length of key and value
    size_t key_len = strlen(key) + 1;
    size_t value_len = strlen(value) + 1;

    //==================== NEW PAIR CREATION ====================//
        // allocate memory for a key value pair
        kv_pair_t* new_pair = malloc(sizeof(kv_pair_t));
        if (new_pair == NULL) {
            // memory allocation fail
            return NULL;
        }
    
        // allocate memory for key
        new_pair->key = malloc(key_len);
        if (new_pair->key == NULL) {
            // memory allocation fail
            free(new_pair);
            return NULL;
        }
    
        // allocate memory for value
        new_pair->value = malloc(value_len);
        if (new_pair->value == NULL) {
            // memory allocation fail
            free(new_pair->key);
            free(new_pair);
            return NULL;
        }
    
    //==================== NEW BUCKET CREATION ====================//
        // allocate memory for a new bucket
        bucket_t* new_bucket = malloc(sizeof(bucket_t));
        if (new_bucket == NULL) {
            free(new_pair->key);
            free(new_pair->value);
            free(new_pair);
            return NULL;
        }
    
        // key and value memory allocated successfully
        strncpy(new_pair->key, key, key_len);
        strncpy(new_pair->value, value, value_len);
    
        new_bucket->pair = new_pair;


    return new_bucket;
}

/**
 * @brief compute the hash for the given key and size of hash-table.
 *      Note: although this is a local function, it is exposed here
 *            for test/grading purposes.
 * @param key the key onto compute the hash
 * @param table_size size of the containing table
 * @return a hash value in range [0..table_size-1], or SIZE_MAX if error
 */
size_t hash_function(dkvs_const_key_t key, size_t size)
{
    if ((key == NULL) || (size == 0))
        return SIZE_MAX;

    size_t hash = 0;
    const size_t key_len = strlen(key);
    for (size_t i = 0; i < key_len; ++i) {
        hash += (unsigned char) key[i];
        hash += (hash << 10);
        hash ^= (hash >> 6);
    }
    hash += (hash << 3);
    hash ^= (hash >> 11);
    hash += (hash << 15);

    return hash % size;
}

void Htable_print(const Htable_t* table) {
    if (table != NULL)
    {
        if (table->size == 0)
        {
            puts("<Empty HashTable>");
            return;
        }
        
        for (size_t i = 0; i < table->size; i++)
        {   
            bucket_t* current_bucket = table->buckets[i]; 
            while (current_bucket != NULL)
            {
                printf("%s: %s\n", current_bucket->pair->key, current_bucket->pair->value);
                current_bucket = current_bucket->next;
            }
        }
    }
    return;
}

int Htable_dump(const Htable_t* table, size_t from, size_t* to, char* buffer, size_t buffer_size) {
    // Check for invalid arguments
    if (table == NULL || to == NULL || buffer == NULL || buffer_size == 0) {
        if (to) *to = from;
        return ERR_INVALID_ARGUMENT;
    }

    size_t curr_len = 0;
    buffer[0] = '\0';

    // If starting from the beginning, print the header with the number of key-value pairs
    if (from == 0) {
        size_t kv_count = 0;
        // Count all key-value pairs in the table
        for (size_t i = 0; i < table->size; ++i) {
            for (bucket_t* curr = table->buckets[i]; curr; curr = curr->next) {
                kv_count++;
            }
        }
        // Write the header to the buffer
        int header_len = snprintf(buffer, buffer_size, "storing %zu key-value pairs:\n", kv_count);
        if (header_len < 0 || (size_t)header_len >= buffer_size) {
            *to = from;
            return ERR_INVALID_CONFIG;
        }
        curr_len = (size_t)header_len;
    }

    // Iterate over the buckets from the given starting index
    for (size_t i = from; i < table->size; ++i) {
        bucket_t* curr = table->buckets[i];
        if (!curr) continue;

        // Use a temporary buffer to accumulate all key-value pairs in this bucket list
        char temp_buf[buffer_size];
        size_t temp_len = 0;
        temp_buf[0] = '\0';

        // Traverse the linked list in the current bucket
        while (curr) {
            // Calculate the length needed for this line
            int line_len = snprintf(NULL, 0, "%s --> %s\n", curr->pair->key, curr->pair->value);
            if (line_len < 0) {
                *to = i;
                return ERR_RUNTIME;
            }

            // Check if adding this line would overflow the temp buffer
            if (temp_len + (size_t)line_len >= buffer_size) {
                // If nothing has been written yet, signal ERR_INVALID_CONFIG
                if (curr_len == 0 && from == i) {
                    *to = from;
                    return ERR_INVALID_CONFIG;
                }
                *to = i;
                return ERR_NONE;
            }

            // Write the key-value pair to the temp buffer
            int written = snprintf(temp_buf + temp_len, buffer_size - temp_len, "%s --> %s\n", curr->pair->key, curr->pair->value);
            if (written < 0) {
                *to = i;
                return ERR_RUNTIME;
            }
            temp_len += (size_t)written;
            curr = curr->next;
        }

        // Check if copying the temp buffer to the main buffer would overflow
        if (curr_len + temp_len >= buffer_size) {
            *to = i;
            return ERR_NONE;
        }

        // Copy the temp buffer to the main buffer
        memcpy(buffer + curr_len, temp_buf, temp_len);
        curr_len += temp_len;
        buffer[curr_len] = '\0';
    }

    // All buckets processed, set 'to' to the end
    *to = table->size;
    return ERR_NONE;
}
