#include<stdio.h>
#include<stdlib.h>
#include<string.h>

typedef struct Node{
    int key;
    char* value;

    struct Node* prev;
    struct Node* next;
} Node;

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

typedef struct LRUCache
{
    int capacity;
    int size;

    Node *head;
    Node *tail;
    HashMap *hashmap;
} LRUCache;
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

HashMapNode * createMapNode(int key , Node * node){
    HashMapNode *newNode = malloc(sizeof(HashMapNode));
    if(newNode == NULL) return NULL;
    newNode->key = key ;
    newNode->next = NULL;
    newNode->node = node;
    return newNode;
}

int hashFunction(HashMap *hashmap , int key){
    if(hashmap== NULL ) return -1;
    int capa = hashmap->capacity;
    int idx = ((key%capa)+capa)%capa;
    return idx;
}

HashMap * createHashMap(int capacity){
    HashMap *hashmap = malloc(sizeof(HashMap));
    if(hashmap == NULL ){
        printf("Memory Allocation failed :\n");
        return NULL;
    }
    hashmap->buckets = calloc(2*capacity,sizeof(HashMapNode *));
    
    if(hashmap->buckets == NULL){
        free(hashmap);
        printf("Memory allocation failed :\n");
        return NULL;
    }
    hashmap->capacity = capacity;
    hashmap->size = 0;  
    return hashmap;
}

LRUCache * createCache(int capacity){
    LRUCache *cache = malloc(sizeof(LRUCache));
    if(cache == NULL){
        printf("Memory Allocation failed :\n");
        return NULL;
    }
    cache->capacity = capacity;
    cache->size = 0;
    cache->head = NULL;
    cache->tail = NULL;
    cache->hashmap = createHashMap(capacity);
    if(cache->hashmap == NULL){
        free(cache);
        printf("Memory allocation failed :\n");
        return NULL;
    }
    return cache;
}

void insertHead(LRUCache *cache, Node *newNode){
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
    if (cache == NULL || node == NULL || cache->size == 0) return;

    if (node->prev != NULL){
        node->prev->next = node->next;
    }else{
        cache->head = node->next;
    }

    if (node->next != NULL){
        node->next->prev = node->prev;
    }
    else{
        cache->tail = node->prev;
    }

    node->prev = NULL;
    node->next = NULL;

    cache->size--;
}

void moveToHead(LRUCache *cache , Node * node){
    if(cache == NULL || node == NULL) return;
    if(node == cache->head ) return;
    removeNode(cache , node);
    insertHead(cache , node);
}

Node * hashMapGet(HashMap * hashmap , int key){
    if(hashmap == NULL) return NULL;
    int idx = hashFunction(hashmap,key);
    HashMapNode * temp = *(hashmap->buckets+idx);
    while(temp!=NULL){
        if(temp->key == key){
            return temp->node;
        }
        temp = temp->next;
    }
    return NULL;
}


void putHashMap(HashMap *hashmap , int key , Node *node){
    if(hashmap == NULL || node == NULL) return;
    int idx = hashFunction(hashmap , key);
    HashMapNode * temp = *(hashmap->buckets+idx);
    while(temp!=NULL){
        if(temp->key ==key){
            temp->node = node;
            return;
        }
        temp = temp->next;
    }
    HashMapNode * newNode = createMapNode(key,node);
    if(*(hashmap->buckets+idx) == NULL){
        *(hashmap->buckets+idx) =  newNode;
        hashmap->size++;
        return;
    }
    
    newNode->next = *(hashmap->buckets+idx);
    *(hashmap->buckets+idx) = newNode;
    hashmap->size++;
}

void hashmapRemove(HashMap * hashmap , int key){
    if(hashmap == NULL) return;
    int idx = hashFunction(hashmap , key);

    if(*(hashmap->buckets+idx) == NULL){
        return;
    }
    HashMapNode * curr = *(hashmap->buckets+idx);
    HashMapNode * pre = NULL;
    if(curr->key == key){
        pre = curr;
        curr=curr->next;
        *(hashmap->buckets+idx)=curr;
        free(pre);
        hashmap->size--;
        return;
    }
    while(curr != NULL){
        if(curr->key == key){
            pre->next = curr->next;
            hashmap->size--;
            free(curr);
            return;
        }
        pre = curr;
        curr = curr->next;
    }
}

char * get (LRUCache * cache , int key){
    if(cache == NULL) return NULL;
    Node *node = hashMapGet(cache->hashmap , key);
    if(node == NULL){
        return NULL;
    }
    moveToHead(cache,node);
    return node->value;
}

void put( LRUCache * cache , int  key , char * data){
    if(cache == NULL || data == NULL) return;
    Node * found = hashMapGet(cache->hashmap , key);
    if(found != NULL){
        free(found->value);
        found->value = malloc(strlen(data)+1);
        if(found->value == NULL){
            printf("Memory Allocation failed :\n");
            return;
        }
        strcpy(found->value,data);
        moveToHead(cache,found);
        return;
    }
    Node *newNode = createNode(key, data);
    if(newNode==NULL) {
        printf("Memory Allocation falied:\n");
        return;
    }
    if(cache->size == cache->capacity){
         Node * eviteNode = cache->tail;
         removeNode(cache,eviteNode);
         hashmapRemove(cache->hashmap , eviteNode->key);
         free(eviteNode->value);
         free(eviteNode);
    }
    insertHead(cache,newNode);
    putHashMap(cache->hashmap , key , newNode);
}
void freeHashmap(HashMap * hashmap){
    if(hashmap == NULL) return;
    for(int i=0;i<hashmap->capacity;i++){
        HashMapNode * head = *(hashmap->buckets + i);
        while(head != NULL){
           HashMapNode * temp = head;
           head = head->next;
           free(temp);
        }
    }
    free(hashmap->buckets);
    free(hashmap);
}
void freeCache(LRUCache * cache){
    if(cache == NULL) return;
    while(cache->head != NULL){
        Node * temp = cache->head;
        cache->head = cache->head->next;
        free(temp);
    }
    freeHashmap(cache->hashmap);
    free(cache);
}
int main(){
    LRUCache *cache = NULL;
    char command[50];
    char value[100];
    int key;

    while (scanf("%49s", command) == 1) {
        if (strcmp(command, "createCache") == 0){
            int capacity;
            if (scanf("%d", &capacity) != 1)
                break;
            if(capacity <= 0 || capacity > 1000){
                printf("Invalid capacity. Please enter a value between 1 and 1000.\n");
                continue;
            }
            cache = createCache(capacity);
        }
        else if (strcmp(command, "put") == 0){
            if (scanf("%d %99s", &key, value) != 2)
                break;
            put(cache, key, value);
        }
        else if (strcmp(command, "get") == 0){
            if (scanf("%d", &key) != 1)
                break;
            char *result = get(cache, key);
            if (result != NULL)
                printf("%s\n", result);
            else
                printf("NULL\n");
        }
        else if (strcmp(command, "exit") == 0){
            freeCache(cache);
            break;
        }
        else{
            printf("Invalid command\n");
        }
    }

    
return 0;
    
}