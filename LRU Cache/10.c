#include<stdio.h>
#include<stdlib.h>
#include<string.h>

typedef struct Node{
    int key;
    char* value;

    struct Node* prev;
    struct Node* next;
} Node;

typedef struct LRUCache{
    int capacity;
    int size;

    Node* head;
    Node* tail;
} LRUCache;

typedef struct HashMapNode{
    int key;
    Node* node;

    struct HashMapNode* next;
} HashMapNode;

typedef struct HashMap{
    int capacity;
    HashMapNode** buckets;
    int size;
} HashMap;

Node * createNode(int key, char* value){
    Node * newNode = malloc(sizeof(Node));
    if(newNode == NULL){
        return NULL;
    }
    newNode->key = key;
    newNode->value = malloc(strlen(value) + 1);
    if(newNode->value == NULL){
        free(newNode);
        return NULL;
    }
    strcpy(newNode->value,value);
    newNode->prev = NULL;
    newNode->next = NULL;
    return newNode;
}

void insertHead(LRUCache *cache , Node * newNode){
    if(cache == NULL|| newNode == NULL) return;
    newNode->prev = NULL;
    if(cache->head == NULL && cache->tail == NULL){
        cache->head = newNode;
        cache->tail = newNode;
        cache->size++;
        return;
    }
    newNode->next = cache->head;
    cache->head->prev = newNode;
    cache->head = newNode;
    
    cache->size++;
}
void removeNode(LRUCache *cache , Node *node){
    if(cache == NULL || node == NULL) return;
    if(cache->head == node  && cache->tail == node){
        cache->head = NULL;
        cache->tail = NULL;
        cache->size--;
        node->prev = NULL;
        node->next = NULL;
        return;
    }
    if(cache->head == node){
        cache->head = cache->head->next;
        cache->head->prev = NULL;
        cache->size--;
        node->prev = NULL;
        node->next = NULL;
        return;
    }
    if(cache->tail == node){
        cache->tail = cache->tail->prev;
        cache->tail->next = NULL;
        cache->size--;
        node->prev = NULL;
        node->next = NULL;
        return;
    }
    Node *temp = cache->head;
    while(temp != NULL){
        if(temp == node){
            temp->prev->next = temp->next;
            temp->next->prev = temp->prev;
            cache->size--;
            node->prev = NULL;
            node->next = NULL;
            return;
        }
        temp = temp->next;
    }
}

void moveToHead(LRUCache *cache , Node * node){
    if(cache == NULL || node == NULL) return;
    if(node == cache->head ) return;
    removeNode(cache , node);
    insertHead(cache , node);
}
int main(){
    return 0;
}