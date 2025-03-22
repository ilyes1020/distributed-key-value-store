#include "hashtable.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdint.h> // for SIZE_MAX
#include "error.h"  // for error codes

// Define bucket_t struct
typedef struct bucket {
    kv_pair_t* pair;
    struct bucket* next;  // for handling collisions (chaining)
} bucket_t;

/**
 * @brief construct a hash-table of the given size.
 * @param size number of buckets in the new hash-table
 * @return the newly allocated hash-table
 */
Htable_t* Htable_construct(size_t size) {
    Htable_t* table = malloc(sizeof(Htable_t));
    if (table != NULL)
    {   
        // set the size
        table->size = size;

        // allocate space for the list of buckets pointers
        bucket_t** buckets = calloc(size, sizeof(bucket_t*));

        if (buckets == NULL) {
            // allocation failed
            free(table);
            return NULL;
        }

        // set the dynamic array of buckets
        table->buckets = buckets;
    }
    return table;  
};

/**
 * @brief free the given hash-table pointer (as well as its content).
 * This pointer is assigne to NULL.
 * @param p_table the hash-table pointer to free (passed by reference)
 */
void Htable_free(Htable_t** p_table) {
    if (p_table != NULL && *p_table != NULL)
    {
        Htable_free_content(*p_table); // free the content of the table
        free(*p_table);                // free the table struct
        *p_table = NULL;               // pointer to NULL
    }
    return;
};

/**
 * @brief free the content of the given hash-table
 * @param table the hash-table to free (passed by reference)
 */
void Htable_free_content(Htable_t* table) {
    if (table != NULL) {

        // interate over all entries
        for (size_t i = 0; i < table->size; i++) {   
            
            bucket_t* bucket = table->buckets[i];
            
            // free the full chain of buckets
            while (bucket != NULL) {
                bucket_t* temp_bucket = bucket;
                bucket = bucket->next;

                if (temp_bucket->pair != NULL) {
                    kv_pair_free(temp_bucket->pair); // Free the pair
                }

                free(temp_bucket);              // free the pointer to the bucket
            }
        }
    }
    return;
};

/**
 * @brief add a key:value pair to hash-table
 * @param table the table where to add
 * @param key the key to which the value shall be associated
 * @param value the value to be added
 * @return 0 on success; error code on error (see error.h)
 */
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

/**
 * @brief Get a value for a given in the given hash-table.
 * @param table The table where to get.
 * @param key The key associated to the wanted value.
 * @return The associated value.
 */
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
        return ERR_OUT_OF_MEMORY;
    }

    // allocate memory for key
    new_pair->key = malloc(key_len);
    if (new_pair->key == NULL) {
        // memory allocation fail
        free(new_pair);
        return ERR_OUT_OF_MEMORY;
    }

    // allocate memory for value
    new_pair->value = malloc(value_len);
    if (new_pair->value == NULL) {
        // memory allocation fail
        free(new_pair->key);
        free(new_pair);
        return ERR_OUT_OF_MEMORY;
    }

//==================== NEW BUCKET CREATION ====================//
    // allocate memory for a new bucket
    bucket_t* new_bucket = malloc(sizeof(bucket_t));
    if (new_bucket == NULL) {
        free(new_pair->key);
        free(new_pair->value);
        free(new_pair);
        return ERR_OUT_OF_MEMORY;
    }

    // key and value memory allocated successfully
    strncpy(new_pair->key, key, key_len);
    strncpy(new_pair->value, value, value_len);

    new_bucket->pair = new_pair;

//==================== HASH TABLE UPDATE ====================//
    // new bucket's next points toward the old bucket at idx
    new_bucket->next    = table->buckets[idx];
    // the new bucket is now at the head of the bucket chain at idx
    table->buckets[idx] = new_bucket;

    // add operation successful
    return ERR_NONE;
};

/**
 * @brief get a value for a given in the given hash-table
 * @param table the table where to get
 * @param key the key associated to the wanted value
 * @return the associated value
 */
dkvs_value_t Htable_get_value(const Htable_t* table, dkvs_const_key_t key) {
    return NULL;
};

/**
 * @brief compute the hash for the given key and size of hash-table.
 *      Note: although this is a local function, it is exposed here
 *            for test/grading purposes.
 * @param key the key onto compute the hash
 * @param table_size size of the containing table
 * @return a hash value in range [0..table_size-1], or SIZE_MAX if error
 */
size_t hash_function(dkvs_const_key_t key, size_t table_size) {
    if ((key == NULL) || (table_size == 0))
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

    return hash % table_size;
}

/**
 * @brief get the content of the table
 *    Note: does NOTHING until week 08.
 * @param table table to read from
 * @return the list of key values from the given table, NULL if a failure occured
 */
kv_list_t *Htable_get_content(const Htable_t* table) {
  return NULL;  
};

/**
 * @brief delete a key:value pair from the hash-table
 *    Note: does NOTHING until week 11.
 * @param table the table where to delete
 * @param key the key which is to be delete
 * @return 0 on success; error code on errror (see error.h)
 */
int Htable_remove_key(Htable_t* table, dkvs_const_key_t key) {
  return 0;  
};

/**
 * @brief free a key-value pair content (both of them)
 * @param kv the key-value pair to free
 */
void kv_pair_free(kv_pair_t *kv) {
    if (kv != NULL) {
        if (kv->key != NULL) {   // Only free if key is not NULL
            free(kv->key);        // Free the key
        }
        if (kv->value != NULL) { // Only free if value is not NULL
            free(kv->value);      // Free the value
        }
        free(kv);                // Free the pair
    }
}

/**
 * @brief free a kv_list and it's content
 *    Note: does NOTHING until week 08.
 * @param list the list to free
 */
void kv_list_free(kv_list_t *list) {
  return;  
};

/**
 * @brief prints the content of a hashtable
 * @param table the table to be printed
 */
void Htable_print(const Htable_t* table) {
  return;  
};