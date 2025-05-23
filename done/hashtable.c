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
        // length of key and value
        size_t key_len = strlen(key) + 1;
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
            if (strncmp(current_bucket->pair->key, key, key_len) == 0) {
                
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
        if (!strncmp(current->pair->key, key, strlen(key)))
        {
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
    if (buffer == NULL || buffer_size == 0) {
        return ERR_INVALID_ARGUMENT;
    }
    
    int curr_len = 0;
    
    //==================/ Header Handling ==================//
    if (from == 0) {

        // Count the stored KV number
        size_t kv_count = 0;
        for (size_t i = 0; i < table->size; i++) {   
            bucket_t* curr_bucket = table->buckets[i];
            while (curr_bucket != NULL) {
                kv_count++;
                curr_bucket = curr_bucket->next;
            }   
        }
        
        // Put the header in the buffer (out)
        curr_len = snprintf(buffer, buffer_size, "storing %zu key-value pairs:\n", kv_count);
        if (curr_len < 0) {
            return ERR_RUNTIME;
        }
    }

    //==================/ KV printing ==================//
    char arrow[5] = " --> ";
    char bucket_list_buf[buffer_size];

    // Iterate through every bucket list
    for (size_t i = from; i < table->size; i++) {

        bucket_t* curr_bucket = table->buckets[i];

        // Try to write the whole bucket list in a buffer
        int bucket_list_buf_len = 0;
        while (curr_bucket != NULL) {

            size_t kv_len = strlen(curr_bucket->pair->key) + strlen(arrow) + strlen(curr_bucket->pair->value);
            
            if (bucket_list_buf_len + kv_len >= buffer_size) {
                // Not possible to write the whole line
                *to = i;
                if (from == *to) {                  
                    return ERR_INVALID_CONFIG;
                }
                return ERR_NONE;
            }
            
            // Try to write the KV pair in the bucket list buffer
            bucket_list_buf_len += snprintf(bucket_list_buf + bucket_list_buf_len, buffer_size - bucket_list_buf_len, "%s%s%s\n", curr_bucket->pair->key, arrow, curr_bucket->pair->value);
            if (bucket_list_buf_len < 0) {
                return ERR_RUNTIME;
            }         
            curr_bucket = curr_bucket->next;            
        }

        if (curr_len + bucket_list_buf_len >= buffer_size) {
            // Not possible to write the whole bucket list in the buffer (out)
            *to = i;
            if (from == *to) {                  
                return ERR_INVALID_CONFIG;
            }
            return ERR_NONE;
        }
        curr_len += snprintf(buffer + curr_len, bucket_list_buf_len, "%s", bucket_list_buf);   
    }

    // Reached the end of the hashtable
    *to = table->size;
    return ERR_NONE;
}