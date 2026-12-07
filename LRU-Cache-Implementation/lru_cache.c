
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define HASH_SIZE 2003

typedef struct Node {
    int key;
    char *data;

    struct Node *prev;
    struct Node *next;

    struct Node *hashNext;
} Node;

typedef struct {
    int capacity;
    int size;

    Node *head;
    Node *tail;

    Node *hashMap[HASH_SIZE];
} LRUCache;

LRUCache cache = {0};

void createCache(int capacity);
char *get(int key);
void put(int key, const char *value);

int hashFunction(int key);
Node *findNode(int key);
void insertIntoHashMap(Node *node);
void removeFromHashMap(int key);

void addToFront(Node *node);
void removeNode(Node *node);
void moveToFront(Node *node);
void removeLRU(void);

char *readToken(void);
void freeCache(void);


int hashFunction(int key)
{
    return (unsigned int)key % HASH_SIZE;
}

Node *findNode(int key)
{
    int index = hashFunction(key);

    Node *current = cache.hashMap[index];

    while (current != NULL) {
        if (current->key == key)
            return current;

        current = current->hashNext;
    }

    return NULL;
}

void insertIntoHashMap(Node *node)
{
    int index = hashFunction(node->key);

    node->hashNext = cache.hashMap[index];
    cache.hashMap[index] = node;
}


void removeFromHashMap(int key)
{
    int index = hashFunction(key);

    Node *current = cache.hashMap[index];
    Node *previous = NULL;

    while (current != NULL) {

        if (current->key == key) {

            if (previous == NULL)
                cache.hashMap[index] = current->hashNext;
            else
                previous->hashNext = current->hashNext;

            current->hashNext = NULL;
            return;
        }

        previous = current;
        current = current->hashNext;
    }
}

void addToFront(Node *node)
{
    node->prev = NULL;
    node->next = cache.head;

    if (cache.head != NULL)
        cache.head->prev = node;
    else
        cache.tail = node;

    cache.head = node;
}

void removeNode(Node *node)
{
    if (node->prev != NULL)
        node->prev->next = node->next;
    else
        cache.head = node->next;

    if (node->next != NULL)
        node->next->prev = node->prev;
    else
        cache.tail = node->prev;

    node->prev = NULL;
    node->next = NULL;
}

void moveToFront(Node *node)
{
    if (node == cache.head)
        return;

    removeNode(node);
    addToFront(node);
}

void removeLRU(void)
{
    if (cache.tail == NULL)
        return;

    Node *node = cache.tail;

    removeNode(node);
    removeFromHashMap(node->key);

    free(node->data);
    free(node);

    cache.size--;
}

void freeCache(void)
{
    Node *current = cache.head;

    while (current != NULL) {
        Node *nextNode = current->next;

        free(current->data);
        free(current);

        current = nextNode;
    }

    cache.head = NULL;
    cache.tail = NULL;
    cache.size = 0;

    for (int i = 0; i < HASH_SIZE; i++)
        cache.hashMap[i] = NULL;
}

void createCache(int capacity)
{
    if (capacity < 1 || capacity > 1000)
        return;

    freeCache();

    cache.capacity = capacity;
    cache.size = 0;
}

char *get(int key)
{
    Node *node = findNode(key);

    if (node == NULL)
        return NULL;

    moveToFront(node);

    return node->data;
}


void put(int key, const char *value)
{
    Node *node = findNode(key);

    if (node != NULL) {

        char *newData = malloc(strlen(value) + 1);

        if (newData == NULL)
            return;

        strcpy(newData, value);

        free(node->data);
        node->data = newData;

        moveToFront(node);
        return;
    }

    node = malloc(sizeof(Node));

    if (node == NULL)
        return;

    node->data = malloc(strlen(value) + 1);

    if (node->data == NULL) {
        free(node);
        return;
    }

    strcpy(node->data, value);

    node->key = key;
    node->prev = NULL;
    node->next = NULL;
    node->hashNext = NULL;

    insertIntoHashMap(node);

    addToFront(node);

    cache.size++;

    if (cache.size > cache.capacity)
        removeLRU();
}

char *readToken(void)
{
    int ch;

    do {
        ch = getchar();
    } while (ch != EOF && isspace((unsigned char)ch));

    if (ch == EOF)
        return NULL;

    size_t length = 0;
    size_t capacity = 16;

    char *token = malloc(capacity);

    if (token == NULL)
        return NULL;

    while (ch != EOF && !isspace((unsigned char)ch)) {

        if (length + 1 >= capacity) {

            capacity *= 2;

            char *temp = realloc(token, capacity);

            if (temp == NULL) {
                free(token);
                return NULL;
            }

            token = temp;
        }

        token[length++] = (char)ch;
        ch = getchar();
    }

    token[length] = '\0';

    return token;
}


/* Copy a string into dynamically allocated memory */
char *copyString(const char *source)
{
    char *copy = malloc(strlen(source) + 1);

    if (copy == NULL)
        return NULL;

    strcpy(copy, source);

    return copy;
}


int main(void)
{
    char command[32];
    int key;
    int capacity;

    char **results = NULL;
    int resultCount = 0;
    int resultCapacity = 0;

    while (scanf("%31s", command) == 1) {

        if (strcmp(command, "createCache") == 0) {

            if (scanf("%d", &capacity) != 1)
                break;

            createCache(capacity);
        }

      
        else if (strcmp(command, "put") == 0) {

            if (scanf("%d", &key) != 1)
                break;

            char *value = readToken();

            if (value == NULL)
                break;

            put(key, value);

            free(value);
        }

        
        else if (strcmp(command, "get") == 0) {

            if (scanf("%d", &key) != 1)
                break;

            char *value = get(key);

            const char *output =
                (value != NULL) ? value : "NULL";

            char *savedResult = copyString(output);

            if (savedResult == NULL)
                break;

            
            if (resultCount == resultCapacity) {

                int newCapacity =
                    (resultCapacity == 0) ? 10 : resultCapacity * 2;

                char **temp = realloc(
                    results,
                    newCapacity * sizeof(char *)
                );

                if (temp == NULL) {
                    free(savedResult);
                    break;
                }

                results = temp;
                resultCapacity = newCapacity;
            }

            results[resultCount++] = savedResult;
        }

        
        else if (strcmp(command, "exit") == 0) {
            break;
        }
    }

    
    for (int i = 0; i < resultCount; i++) {
        printf("%s\n", results[i]);
        free(results[i]);
    }

    free(results);

    freeCache();

    return 0;
}
