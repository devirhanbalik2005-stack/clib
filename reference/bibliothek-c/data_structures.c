#include "data_structures.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* =========================================================
   INTERNE HILFSFUNKTIONEN FUER WACHSTUM
   ========================================================= */

/* Prueft, ob eine Wachstumsstrategie gueltig ist. */
static bool ds_growth_valid(DsGrowth growth)
{
    return growth == DS_GROWTH_PLUS_ONE || growth == DS_GROWTH_DOUBLE;
}

/* Berechnet die naechste Kapazitaet (+1 oder *2) mit Ueberlaufpruefung. */
static bool ds_next_capacity(size_t capacity,
                             DsGrowth growth,
                             size_t elementSize,
                             size_t *out)
{
    size_t next;

    if (growth == DS_GROWTH_DOUBLE)
    {
        if (capacity == 0)
        {
            next = 4;
        }
        else
        {
            if (capacity > SIZE_MAX / 2)
            {
                return false;
            }

            next = capacity * 2;
        }
    }
    else
    {
        if (capacity == SIZE_MAX)
        {
            return false;
        }

        next = capacity + 1;
    }

    if (next > SIZE_MAX / elementSize)
    {
        return false;
    }

    *out = next;

    return true;
}

/* Vergroessert einen Puffer nach der Strategie. Gibt den neuen Zeiger zurueck oder NULL
   (dann bleibt alles unveraendert). Bei Erfolg wird *capacity aktualisiert. */
static void *ds_grow(void *data, size_t *capacity, DsGrowth growth, size_t elementSize)
{
    size_t newCapacity;

    if (!ds_next_capacity(*capacity, growth, elementSize, &newCapacity))
    {
        return NULL;
    }

    void *temp = realloc(data, newCapacity * elementSize);

    if (temp == NULL)
    {
        return NULL;
    }

    *capacity = newCapacity;

    return temp;
}

/* Reserviert einen Puffer fuer count Elemente (NULL bei 0 oder Fehler); *ok zeigt den Erfolg. */
static void *ds_alloc(size_t count, size_t elementSize, bool *ok)
{
    *ok = true;

    if (count == 0)
    {
        return NULL;
    }

    if (count > SIZE_MAX / elementSize)
    {
        *ok = false;
        return NULL;
    }

    void *ptr = malloc(count * elementSize);

    if (ptr == NULL)
    {
        *ok = false;
    }

    return ptr;
}

#define HASHTABLE_MIN_CAPACITY 8

/* =========================================================
   GRAPH
   ========================================================= */

/* Interner Helfer: prueft beide Knoten auf Gueltigkeit. */
static bool Graph_IsValid(const Graph *graph, size_t source, size_t destination)
{
    return graph != NULL &&
           graph->adjacency_matrix != NULL &&
           source < graph->vertex_count &&
           destination < graph->vertex_count;
}

/* Initialisiert den Graphen; bei Fehler bleibt er leer und Free ist sicher. */
bool Graph_Init(Graph *graph, size_t vertex_count, bool directed)
{
    if (graph == NULL)
    {
        return false;
    }

    graph->adjacency_matrix = NULL;
    graph->vertex_count = 0;
    graph->edge_count = 0;
    graph->directed = directed;

    if (vertex_count == 0 || vertex_count > SIZE_MAX / vertex_count)
    {
        return false;
    }

    size_t matrix_size = vertex_count * vertex_count;

    if (matrix_size > SIZE_MAX / sizeof(bool))
    {
        return false;
    }

    graph->adjacency_matrix = calloc(matrix_size, sizeof(bool));

    if (graph->adjacency_matrix == NULL)
    {
        return false;
    }

    graph->vertex_count = vertex_count;

    return true;
}

/* Fuegt eine Kante ein (ungerichtet: in beide Richtungen). */
bool Graph_AddEdge(Graph *graph, size_t source, size_t destination)
{
    if (!Graph_IsValid(graph, source, destination))
    {
        return false;
    }

    size_t forward = source * graph->vertex_count + destination;

    if (graph->adjacency_matrix[forward])
    {
        return false;
    }

    graph->adjacency_matrix[forward] = true;

    if (!graph->directed)
    {
        graph->adjacency_matrix[destination * graph->vertex_count + source] = true;
    }

    graph->edge_count++;

    return true;
}

/* Entfernt eine Kante (ungerichtet: in beide Richtungen). */
bool Graph_RemoveEdge(Graph *graph, size_t source, size_t destination)
{
    if (!Graph_IsValid(graph, source, destination))
    {
        return false;
    }

    size_t forward = source * graph->vertex_count + destination;

    if (!graph->adjacency_matrix[forward])
    {
        return false;
    }

    graph->adjacency_matrix[forward] = false;

    if (!graph->directed)
    {
        graph->adjacency_matrix[destination * graph->vertex_count + source] = false;
    }

    graph->edge_count--;

    return true;
}

/* true, wenn die Kante existiert. */
bool Graph_HasEdge(const Graph *graph, size_t source, size_t destination)
{
    return Graph_IsValid(graph, source, destination) &&
           graph->adjacency_matrix[source * graph->vertex_count + destination];
}

/* Gibt die Anzahl der Knoten zurueck. */
size_t Graph_GetVertexCount(const Graph *graph)
{
    return graph == NULL ? 0 : graph->vertex_count;
}

/* Gibt die Anzahl der Kanten zurueck. */
size_t Graph_GetEdgeCount(const Graph *graph)
{
    return graph == NULL ? 0 : graph->edge_count;
}

/* Zaehlt die ausgehenden Nachbarn von vertex. */
ptrdiff_t Graph_GetNeighborCount(const Graph *graph, size_t vertex)
{
    if (graph == NULL || graph->adjacency_matrix == NULL || vertex >= graph->vertex_count)
    {
        return -1;
    }

    ptrdiff_t count = 0;

    for (size_t i = 0; i < graph->vertex_count; i++)
    {
        if (graph->adjacency_matrix[vertex * graph->vertex_count + i])
        {
            count++;
        }
    }

    return count;
}

/* Entfernt alle Kanten. */
void Graph_Clear(Graph *graph)
{
    if (graph == NULL || graph->adjacency_matrix == NULL)
    {
        return;
    }

    memset(graph->adjacency_matrix, 0,
           graph->vertex_count * graph->vertex_count * sizeof(bool));

    graph->edge_count = 0;
}

/* Gibt den Speicher frei. */
void Graph_Free(Graph *graph)
{
    if (graph == NULL)
    {
        return;
    }

    free(graph->adjacency_matrix);

    graph->adjacency_matrix = NULL;
    graph->vertex_count = 0;
    graph->edge_count = 0;
    graph->directed = false;
}

/* ======================================================================
   Datentyp int
   ====================================================================== */

/* =========================================================
   DYNAMIC ARRAY
   ========================================================= */

/* Initialisiert das Array; bei Fehler bleibt es in einem gueltigen, leeren Zustand. */
bool DynamicArray_Init(DynamicArray *array, size_t capacity, DsGrowth growth)
{
    if (array == NULL)
    {
        return false;
    }

    array->data = NULL;
    array->count = 0;
    array->capacity = 0;
    array->growth = DS_GROWTH_DOUBLE;

    if (!ds_growth_valid(growth))
    {
        return false;
    }

    bool ok;
    array->data = ds_alloc(capacity, sizeof(int), &ok);

    if (!ok)
    {
        return false;
    }

    array->capacity = capacity;
    array->growth = growth;

    return true;
}

/* Interner Helfer: sorgt dafuer, dass mindestens ein Platz frei ist. */
static bool DynamicArray_EnsureSpace(DynamicArray *array)
{
    if (array->count < array->capacity)
    {
        return true;
    }

    void *temp = ds_grow(array->data, &array->capacity, array->growth, sizeof(int));

    if (temp == NULL)
    {
        return false;
    }

    array->data = temp;

    return true;
}

/* Haengt value am Ende an. */
bool DynamicArray_Push(DynamicArray *array, int value)
{
    if (array == NULL || !DynamicArray_EnsureSpace(array))
    {
        return false;
    }

    array->data[array->count] = value;
    array->count++;

    return true;
}

/* Entfernt das letzte Element und liefert es in *value. */
bool DynamicArray_Pop(DynamicArray *array, int *value)
{
    if (array == NULL || value == NULL || array->count == 0)
    {
        return false;
    }

    array->count--;
    *value = array->data[array->count];

    return true;
}

/* Fuegt value an Position index ein und verschiebt die Folgeelemente. */
bool DynamicArray_Insert(DynamicArray *array, size_t index, int value)
{
    if (array == NULL || index > array->count || !DynamicArray_EnsureSpace(array))
    {
        return false;
    }

    if (index < array->count)
    {
        memmove(&array->data[index + 1],
                &array->data[index],
                (array->count - index) * sizeof(int));
    }

    array->data[index] = value;
    array->count++;

    return true;
}

/* Entfernt das Element an Position index und schliesst die Luecke. */
bool DynamicArray_Remove(DynamicArray *array, size_t index)
{
    if (array == NULL || index >= array->count)
    {
        return false;
    }

    memmove(&array->data[index],
            &array->data[index + 1],
            (array->count - index - 1) * sizeof(int));

    array->count--;

    return true;
}

/* Liest das Element an Position index. */
bool DynamicArray_Get(const DynamicArray *array, size_t index, int *value)
{
    if (array == NULL || value == NULL || index >= array->count)
    {
        return false;
    }

    *value = array->data[index];

    return true;
}

/* Ueberschreibt das Element an Position index. */
bool DynamicArray_Set(DynamicArray *array, size_t index, int value)
{
    if (array == NULL || index >= array->count)
    {
        return false;
    }

    array->data[index] = value;

    return true;
}

/* Gibt die Anzahl der Elemente zurueck. */
size_t DynamicArray_GetCount(const DynamicArray *array)
{
    return array == NULL ? 0 : array->count;
}

/* Gibt die Kapazitaet zurueck. */
size_t DynamicArray_GetCapacity(const DynamicArray *array)
{
    return array == NULL ? 0 : array->capacity;
}

/* Setzt die Elementanzahl auf 0, der Speicher bleibt erhalten. */
void DynamicArray_Clear(DynamicArray *array)
{
    if (array != NULL)
    {
        array->count = 0;
    }
}

/* Gibt den Speicher frei und setzt die Struktur zurueck. */
void DynamicArray_Free(DynamicArray *array)
{
    if (array == NULL)
    {
        return;
    }

    free(array->data);

    array->data = NULL;
    array->count = 0;
    array->capacity = 0;
}

/* =========================================================
   LINKED LIST
   ========================================================= */

/* Interner Helfer: legt einen neuen Knoten an. */
static LinkedListNode *LinkedList_NewNode(int value)
{
    LinkedListNode *node = malloc(sizeof(LinkedListNode));

    if (node == NULL)
    {
        return NULL;
    }

    node->value = value;
    node->next = NULL;

    return node;
}

/* Interner Helfer: liefert den Knoten an Position index (index muss gueltig sein). */
static LinkedListNode *LinkedList_NodeAt(const LinkedList *list, size_t index)
{
    LinkedListNode *current = list->head;

    for (size_t i = 0; i < index; i++)
    {
        current = current->next;
    }

    return current;
}

/* Initialisiert eine leere Liste. */
void LinkedList_Init(LinkedList *list)
{
    if (list == NULL)
    {
        return;
    }

    list->head = NULL;
    list->tail = NULL;
    list->size = 0;
}

/* Fuegt value vorn ein. */
bool LinkedList_PushFront(LinkedList *list, int value)
{
    if (list == NULL)
    {
        return false;
    }

    LinkedListNode *node = LinkedList_NewNode(value);

    if (node == NULL)
    {
        return false;
    }

    node->next = list->head;
    list->head = node;

    if (list->tail == NULL)
    {
        list->tail = node;
    }

    list->size++;

    return true;
}

/* Fuegt value hinten ein (ueber den tail-Zeiger in O(1)). */
bool LinkedList_PushBack(LinkedList *list, int value)
{
    if (list == NULL)
    {
        return false;
    }

    LinkedListNode *node = LinkedList_NewNode(value);

    if (node == NULL)
    {
        return false;
    }

    if (list->tail == NULL)
    {
        list->head = node;
    }
    else
    {
        list->tail->next = node;
    }

    list->tail = node;
    list->size++;

    return true;
}

/* Fuegt value an Position index ein. */
bool LinkedList_Insert(LinkedList *list, size_t index, int value)
{
    if (list == NULL || index > list->size)
    {
        return false;
    }

    if (index == 0)
    {
        return LinkedList_PushFront(list, value);
    }

    if (index == list->size)
    {
        return LinkedList_PushBack(list, value);
    }

    LinkedListNode *node = LinkedList_NewNode(value);

    if (node == NULL)
    {
        return false;
    }

    LinkedListNode *previous = LinkedList_NodeAt(list, index - 1);

    node->next = previous->next;
    previous->next = node;
    list->size++;

    return true;
}

/* Entfernt das Element an Position index und pflegt head und tail. */
bool LinkedList_Remove(LinkedList *list, size_t index)
{
    if (list == NULL || index >= list->size)
    {
        return false;
    }

    LinkedListNode *removed;

    if (index == 0)
    {
        removed = list->head;
        list->head = removed->next;

        if (list->head == NULL)
        {
            list->tail = NULL;
        }
    }
    else
    {
        LinkedListNode *previous = LinkedList_NodeAt(list, index - 1);

        removed = previous->next;
        previous->next = removed->next;

        if (removed == list->tail)
        {
            list->tail = previous;
        }
    }

    free(removed);
    list->size--;

    return true;
}

/* Liest das Element an Position index. */
bool LinkedList_Get(const LinkedList *list, size_t index, int *value)
{
    if (list == NULL || value == NULL || index >= list->size)
    {
        return false;
    }

    *value = LinkedList_NodeAt(list, index)->value;

    return true;
}

/* Ueberschreibt das Element an Position index. */
bool LinkedList_Set(LinkedList *list, size_t index, int value)
{
    if (list == NULL || index >= list->size)
    {
        return false;
    }

    LinkedList_NodeAt(list, index)->value = value;

    return true;
}

/* Sucht den Wert und gibt seinen Index zurueck, sonst -1. */
ptrdiff_t LinkedList_IndexOf(const LinkedList *list, int value)
{
    if (list == NULL)
    {
        return -1;
    }

    const LinkedListNode *current = list->head;
    ptrdiff_t index = 0;

    while (current != NULL)
    {
        if (current->value == value)
        {
            return index;
        }

        current = current->next;
        index++;
    }

    return -1;
}

/* true, wenn der Wert vorkommt. */
bool LinkedList_Contains(const LinkedList *list, int value)
{
    return LinkedList_IndexOf(list, value) != -1;
}

/* Gibt die Anzahl der Elemente zurueck. */
size_t LinkedList_GetCount(const LinkedList *list)
{
    return list == NULL ? 0 : list->size;
}

/* Gibt alle Knoten frei. */
void LinkedList_Clear(LinkedList *list)
{
    if (list == NULL)
    {
        return;
    }

    LinkedListNode *current = list->head;

    while (current != NULL)
    {
        LinkedListNode *next = current->next;

        free(current);

        current = next;
    }

    list->head = NULL;
    list->tail = NULL;
    list->size = 0;
}

/* Gibt alle Knoten frei (wie Clear). */
void LinkedList_Free(LinkedList *list)
{
    LinkedList_Clear(list);
}

/* =========================================================
   STACK
   ========================================================= */

/* Initialisiert den Stack; bei Fehler bleibt er in einem gueltigen, leeren Zustand. */
bool Stack_Init(Stack *stack, size_t capacity, DsGrowth growth)
{
    if (stack == NULL)
    {
        return false;
    }

    stack->data = NULL;
    stack->count = 0;
    stack->capacity = 0;
    stack->growth = DS_GROWTH_DOUBLE;

    if (!ds_growth_valid(growth))
    {
        return false;
    }

    bool ok;
    stack->data = ds_alloc(capacity, sizeof(int), &ok);

    if (!ok)
    {
        return false;
    }

    stack->capacity = capacity;
    stack->growth = growth;

    return true;
}

/* Legt value oben auf den Stack und waechst bei Bedarf. */
bool Stack_Push(Stack *stack, int value)
{
    if (stack == NULL)
    {
        return false;
    }

    if (stack->count == stack->capacity)
    {
        void *temp = ds_grow(stack->data, &stack->capacity, stack->growth, sizeof(int));

        if (temp == NULL)
        {
            return false;
        }

        stack->data = temp;
    }

    stack->data[stack->count] = value;
    stack->count++;

    return true;
}

/* Nimmt das oberste Element herunter. */
bool Stack_Pop(Stack *stack, int *value)
{
    if (stack == NULL || value == NULL || stack->count == 0)
    {
        return false;
    }

    stack->count--;
    *value = stack->data[stack->count];

    return true;
}

/* Liest das oberste Element ohne Entfernen. */
bool Stack_Peek(const Stack *stack, int *value)
{
    if (stack == NULL || value == NULL || stack->count == 0)
    {
        return false;
    }

    *value = stack->data[stack->count - 1];

    return true;
}

/* true, wenn der Stack leer ist (auch bei NULL). */
bool Stack_IsEmpty(const Stack *stack)
{
    return stack == NULL || stack->count == 0;
}

/* Gibt die Anzahl der Elemente zurueck. */
size_t Stack_GetCount(const Stack *stack)
{
    return stack == NULL ? 0 : stack->count;
}

/* Leert den Stack, der Speicher bleibt erhalten. */
void Stack_Clear(Stack *stack)
{
    if (stack != NULL)
    {
        stack->count = 0;
    }
}

/* Gibt den Speicher frei. */
void Stack_Free(Stack *stack)
{
    if (stack == NULL)
    {
        return;
    }

    free(stack->data);

    stack->data = NULL;
    stack->count = 0;
    stack->capacity = 0;
}

/* =========================================================
   QUEUE
   ========================================================= */

/* Initialisiert die Queue; bei Fehler bleibt sie in einem gueltigen, leeren Zustand. */
bool Queue_Init(Queue *queue, size_t capacity, DsGrowth growth)
{
    if (queue == NULL)
    {
        return false;
    }

    queue->data = NULL;
    queue->front = 0;
    queue->rear = 0;
    queue->count = 0;
    queue->capacity = 0;
    queue->growth = DS_GROWTH_DOUBLE;

    if (!ds_growth_valid(growth))
    {
        return false;
    }

    bool ok;
    queue->data = ds_alloc(capacity, sizeof(int), &ok);

    if (!ok)
    {
        return false;
    }

    queue->capacity = capacity;
    queue->growth = growth;

    return true;
}

/* Interner Helfer: vergroessert den Ringpuffer, wenn er voll ist, und ordnet die Elemente neu. */
static bool Queue_EnsureSpace(Queue *queue)
{
    if (queue->count < queue->capacity)
    {
        return true;
    }

    size_t newCapacity;

    if (!ds_next_capacity(queue->capacity, queue->growth, sizeof(int), &newCapacity))
    {
        return false;
    }

    int *newData = malloc(newCapacity * sizeof(int));

    if (newData == NULL)
    {
        return false;
    }

    for (size_t i = 0; i < queue->count; i++)
    {
        newData[i] = queue->data[(queue->front + i) % queue->capacity];
    }

    free(queue->data);

    queue->data = newData;
    queue->capacity = newCapacity;
    queue->front = 0;
    queue->rear = queue->count;

    return true;
}

/* Haengt value hinten an. */
bool Queue_Enqueue(Queue *queue, int value)
{
    if (queue == NULL || !Queue_EnsureSpace(queue))
    {
        return false;
    }

    queue->data[queue->rear] = value;
    queue->rear = (queue->rear + 1) % queue->capacity;
    queue->count++;

    return true;
}

/* Entfernt das vorderste Element. */
bool Queue_Dequeue(Queue *queue, int *value)
{
    if (queue == NULL || value == NULL || queue->count == 0)
    {
        return false;
    }

    *value = queue->data[queue->front];
    queue->front = (queue->front + 1) % queue->capacity;
    queue->count--;

    return true;
}

/* Liest das vorderste Element ohne Entfernen. */
bool Queue_Peek(const Queue *queue, int *value)
{
    if (queue == NULL || value == NULL || queue->count == 0)
    {
        return false;
    }

    *value = queue->data[queue->front];

    return true;
}

/* true, wenn die Queue leer ist (auch bei NULL). */
bool Queue_IsEmpty(const Queue *queue)
{
    return queue == NULL || queue->count == 0;
}

/* Gibt die Anzahl der Elemente zurueck. */
size_t Queue_GetCount(const Queue *queue)
{
    return queue == NULL ? 0 : queue->count;
}

/* Leert die Queue, der Speicher bleibt erhalten. */
void Queue_Clear(Queue *queue)
{
    if (queue == NULL)
    {
        return;
    }

    queue->front = 0;
    queue->rear = 0;
    queue->count = 0;
}

/* Gibt den Speicher frei. */
void Queue_Free(Queue *queue)
{
    if (queue == NULL)
    {
        return;
    }

    free(queue->data);

    queue->data = NULL;
    queue->front = 0;
    queue->rear = 0;
    queue->count = 0;
    queue->capacity = 0;
}

/* =========================================================
   HASH TABLE
   ========================================================= */

/* Interner Helfer: mischt die Bits des Schluessels und berechnet den Startindex. */
static size_t HashTable_StartIndex(int key, size_t capacity)
{
    uint32_t hash = (uint32_t)key;

    hash ^= hash >> 16;
    hash *= 0x7feb352dU;
    hash ^= hash >> 15;
    hash *= 0x846ca68bU;
    hash ^= hash >> 16;

    return (size_t)hash % capacity;
}

/* Interner Helfer: sucht key. Liefert true und den Slot, wenn gefunden; sonst false und
   den ersten freien Slot (SIZE_MAX, falls die Tabelle komplett voll ist). */
static bool HashTable_FindSlot(const HashTable *table, int key, size_t *slot)
{
    size_t index = HashTable_StartIndex(key, table->capacity);

    for (size_t i = 0; i < table->capacity; i++)
    {
        if (!table->used[index])
        {
            *slot = index;
            return false;
        }

        if (table->keys[index] == key)
        {
            *slot = index;
            return true;
        }

        index = (index + 1) % table->capacity;
    }

    *slot = SIZE_MAX;

    return false;
}

/* Interner Helfer: legt neue Arrays an und sortiert alle Eintraege neu ein. */
static bool HashTable_Resize(HashTable *table, size_t newCapacity)
{
    if (newCapacity > SIZE_MAX / sizeof(int))
    {
        return false;
    }

    HashTable bigger;

    bigger.keys = malloc(newCapacity * sizeof(int));
    bigger.values = malloc(newCapacity * sizeof(int));
    bigger.used = calloc(newCapacity, sizeof(bool));
    bigger.capacity = newCapacity;
    bigger.count = 0;

    if (bigger.keys == NULL || bigger.values == NULL || bigger.used == NULL)
    {
        free(bigger.keys);
        free(bigger.values);
        free(bigger.used);

        return false;
    }

    for (size_t i = 0; i < table->capacity; i++)
    {
        if (table->used[i])
        {
            size_t slot;

            HashTable_FindSlot(&bigger, table->keys[i], &slot);

            bigger.keys[slot] = table->keys[i];
            bigger.values[slot] = table->values[i];
            bigger.used[slot] = true;
            bigger.count++;
        }
    }

    free(table->keys);
    free(table->values);
    free(table->used);

    *table = bigger;

    return true;
}

/* Initialisiert die Tabelle (mindestens 8 Plaetze). */
bool HashTable_Init(HashTable *table, size_t capacity)
{
    if (table == NULL)
    {
        return false;
    }

    table->keys = NULL;
    table->values = NULL;
    table->used = NULL;
    table->capacity = 0;
    table->count = 0;

    if (capacity < HASHTABLE_MIN_CAPACITY)
    {
        capacity = HASHTABLE_MIN_CAPACITY;
    }

    if (capacity > SIZE_MAX / sizeof(int))
    {
        return false;
    }

    table->keys = malloc(capacity * sizeof(int));
    table->values = malloc(capacity * sizeof(int));
    table->used = calloc(capacity, sizeof(bool));

    if (table->keys == NULL || table->values == NULL || table->used == NULL)
    {
        free(table->keys);
        free(table->values);
        free(table->used);

        table->keys = NULL;
        table->values = NULL;
        table->used = NULL;

        return false;
    }

    table->capacity = capacity;

    return true;
}

/* Fuegt key/value ein, ueberschreibt vorhandene Schluessel und vergroessert bei 75 % Fuellung. */
bool HashTable_Insert(HashTable *table, int key, int value)
{
    if (table == NULL || table->capacity == 0)
    {
        return false;
    }

    size_t slot;

    if (HashTable_FindSlot(table, key, &slot))
    {
        table->values[slot] = value;
        return true;
    }

    if (table->count + 1 > table->capacity - table->capacity / 4)
    {
        if (table->capacity > SIZE_MAX / 2 ||
            !HashTable_Resize(table, table->capacity * 2))
        {
            return false;
        }

        HashTable_FindSlot(table, key, &slot);
    }

    if (slot == SIZE_MAX)
    {
        return false;
    }

    table->keys[slot] = key;
    table->values[slot] = value;
    table->used[slot] = true;
    table->count++;

    return true;
}

/* Liest den Wert zu key. */
bool HashTable_Get(const HashTable *table, int key, int *value)
{
    if (table == NULL || value == NULL || table->capacity == 0)
    {
        return false;
    }

    size_t slot;

    if (!HashTable_FindSlot(table, key, &slot))
    {
        return false;
    }

    *value = table->values[slot];

    return true;
}

/* true, wenn key vorhanden ist. */
bool HashTable_Contains(const HashTable *table, int key)
{
    int value;

    return HashTable_Get(table, key, &value);
}

/* Entfernt key und rueckt nachfolgende Eintraege nach, damit keine Suchkette reisst. */
bool HashTable_Remove(HashTable *table, int key)
{
    if (table == NULL || table->capacity == 0)
    {
        return false;
    }

    size_t hole;

    if (!HashTable_FindSlot(table, key, &hole))
    {
        return false;
    }

    table->used[hole] = false;
    table->count--;

    size_t next = hole;

    while (true)
    {
        next = (next + 1) % table->capacity;

        if (!table->used[next])
        {
            break;
        }

        size_t ideal = HashTable_StartIndex(table->keys[next], table->capacity);

        /* Der Eintrag darf in die Luecke, wenn sein Wunschplatz nicht zwischen hole und next liegt. */
        bool ideal_in_range = (hole <= next)
            ? (ideal > hole && ideal <= next)
            : (ideal > hole || ideal <= next);

        if (!ideal_in_range)
        {
            table->keys[hole] = table->keys[next];
            table->values[hole] = table->values[next];
            table->used[hole] = true;
            table->used[next] = false;

            hole = next;
        }
    }

    return true;
}

/* Gibt die Anzahl der Eintraege zurueck. */
size_t HashTable_GetCount(const HashTable *table)
{
    return table == NULL ? 0 : table->count;
}

/* Entfernt alle Eintraege, der Speicher bleibt erhalten. */
void HashTable_Clear(HashTable *table)
{
    if (table == NULL || table->used == NULL)
    {
        return;
    }

    memset(table->used, 0, table->capacity * sizeof(bool));

    table->count = 0;
}

/* Gibt den Speicher frei. */
void HashTable_Free(HashTable *table)
{
    if (table == NULL)
    {
        return;
    }

    free(table->keys);
    free(table->values);
    free(table->used);

    table->keys = NULL;
    table->values = NULL;
    table->used = NULL;
    table->capacity = 0;
    table->count = 0;
}

/* =========================================================
   HEAP
   ========================================================= */

/* Interner Helfer: true, wenn a im aktuellen Modus vor b stehen muss. */
static bool Heap_HasHigherPriority(const Heap *heap, int a, int b)
{
    return heap->mode == HEAP_MIN ? a < b : a > b;
}

/* Initialisiert den Heap; bei Fehler bleibt er in einem gueltigen, leeren Zustand. */
bool Heap_Init(Heap *heap, size_t capacity, HeapMode mode, DsGrowth growth)
{
    if (heap == NULL)
    {
        return false;
    }

    heap->data = NULL;
    heap->size = 0;
    heap->capacity = 0;
    heap->mode = HEAP_MAX;
    heap->growth = DS_GROWTH_DOUBLE;

    if (!ds_growth_valid(growth) || (mode != HEAP_MIN && mode != HEAP_MAX))
    {
        return false;
    }

    bool ok;
    heap->data = ds_alloc(capacity, sizeof(int), &ok);

    if (!ok)
    {
        return false;
    }

    heap->capacity = capacity;
    heap->mode = mode;
    heap->growth = growth;

    return true;
}

/* Fuegt value ein und schiebt es nach oben, bis die Heap-Eigenschaft gilt. */
bool Heap_Push(Heap *heap, int value)
{
    if (heap == NULL)
    {
        return false;
    }

    if (heap->size == heap->capacity)
    {
        void *temp = ds_grow(heap->data, &heap->capacity, heap->growth, sizeof(int));

        if (temp == NULL)
        {
            return false;
        }

        heap->data = temp;
    }

    size_t index = heap->size;

    heap->data[index] = value;
    heap->size++;

    while (index > 0)
    {
        size_t parent = (index - 1) / 2;

        if (!Heap_HasHigherPriority(heap, heap->data[index], heap->data[parent]))
        {
            break;
        }

        int temp = heap->data[index];
        heap->data[index] = heap->data[parent];
        heap->data[parent] = temp;

        index = parent;
    }

    return true;
}

/* Entfernt das oberste Element und laesst das letzte nach unten sinken. */
bool Heap_Pop(Heap *heap, int *value)
{
    if (heap == NULL || value == NULL || heap->size == 0)
    {
        return false;
    }

    *value = heap->data[0];

    heap->size--;

    if (heap->size == 0)
    {
        return true;
    }

    heap->data[0] = heap->data[heap->size];

    size_t index = 0;

    while (true)
    {
        size_t left = index * 2 + 1;
        size_t right = left + 1;
        size_t best = index;

        if (left < heap->size &&
            Heap_HasHigherPriority(heap, heap->data[left], heap->data[best]))
        {
            best = left;
        }

        if (right < heap->size &&
            Heap_HasHigherPriority(heap, heap->data[right], heap->data[best]))
        {
            best = right;
        }

        if (best == index)
        {
            break;
        }

        int temp = heap->data[index];
        heap->data[index] = heap->data[best];
        heap->data[best] = temp;

        index = best;
    }

    return true;
}

/* Liest das oberste Element ohne Entfernen. */
bool Heap_Peek(const Heap *heap, int *value)
{
    if (heap == NULL || value == NULL || heap->size == 0)
    {
        return false;
    }

    *value = heap->data[0];

    return true;
}

/* true, wenn der Heap leer ist (auch bei NULL). */
bool Heap_IsEmpty(const Heap *heap)
{
    return heap == NULL || heap->size == 0;
}

/* Gibt die Anzahl der Elemente zurueck. */
size_t Heap_GetCount(const Heap *heap)
{
    return heap == NULL ? 0 : heap->size;
}

/* Leert den Heap, der Speicher bleibt erhalten. */
void Heap_Clear(Heap *heap)
{
    if (heap != NULL)
    {
        heap->size = 0;
    }
}

/* Gibt den Speicher frei. */
void Heap_Free(Heap *heap)
{
    if (heap == NULL)
    {
        return;
    }

    free(heap->data);

    heap->data = NULL;
    heap->size = 0;
    heap->capacity = 0;
}

/* =========================================================
   PRIORITY QUEUE
   ========================================================= */

/* Interner Helfer: true, wenn a vor b herauskommen muss (Prioritaet, bei Gleichstand der aeltere). */
static bool PriorityQueue_Before(const PriorityQueue *queue,
                                 const PriorityQueueNode *a,
                                 const PriorityQueueNode *b)
{
    if (a->priority != b->priority)
    {
        return queue->mode == HEAP_MIN ? a->priority < b->priority
                                       : a->priority > b->priority;
    }

    return a->order < b->order;
}

/* Interner Helfer: vertauscht zwei Knoten. */
static void PriorityQueue_Swap(PriorityQueueNode *a, PriorityQueueNode *b)
{
    PriorityQueueNode temp = *a;
    *a = *b;
    *b = temp;
}

/* Initialisiert die Queue; bei Fehler bleibt sie in einem gueltigen, leeren Zustand. */
bool PriorityQueue_Init(PriorityQueue *queue, size_t capacity, HeapMode mode, DsGrowth growth)
{
    if (queue == NULL)
    {
        return false;
    }

    queue->data = NULL;
    queue->size = 0;
    queue->capacity = 0;
    queue->nextOrder = 0;
    queue->mode = HEAP_MAX;
    queue->growth = DS_GROWTH_DOUBLE;

    if (!ds_growth_valid(growth) || (mode != HEAP_MIN && mode != HEAP_MAX))
    {
        return false;
    }

    bool ok;
    queue->data = ds_alloc(capacity, sizeof(PriorityQueueNode), &ok);

    if (!ok)
    {
        return false;
    }

    queue->capacity = capacity;
    queue->mode = mode;
    queue->growth = growth;

    return true;
}

/* Fuegt value mit priority ein und sortiert es per Heap-Schritt nach oben. */
bool PriorityQueue_Enqueue(PriorityQueue *queue, int value, int priority)
{
    if (queue == NULL)
    {
        return false;
    }

    if (queue->size == queue->capacity)
    {
        void *temp = ds_grow(queue->data, &queue->capacity, queue->growth,
                             sizeof(PriorityQueueNode));

        if (temp == NULL)
        {
            return false;
        }

        queue->data = temp;
    }

    size_t index = queue->size;

    queue->data[index].value = value;
    queue->data[index].priority = priority;
    queue->data[index].order = queue->nextOrder++;
    queue->size++;

    while (index > 0)
    {
        size_t parent = (index - 1) / 2;

        if (!PriorityQueue_Before(queue, &queue->data[index], &queue->data[parent]))
        {
            break;
        }

        PriorityQueue_Swap(&queue->data[index], &queue->data[parent]);

        index = parent;
    }

    return true;
}

/* Entfernt das wichtigste Element und laesst das letzte nach unten sinken. */
bool PriorityQueue_Dequeue(PriorityQueue *queue, int *value, int *priority)
{
    if (queue == NULL || value == NULL || queue->size == 0)
    {
        return false;
    }

    *value = queue->data[0].value;

    if (priority != NULL)
    {
        *priority = queue->data[0].priority;
    }

    queue->size--;

    if (queue->size == 0)
    {
        return true;
    }

    queue->data[0] = queue->data[queue->size];

    size_t index = 0;

    while (true)
    {
        size_t left = index * 2 + 1;
        size_t right = left + 1;
        size_t best = index;

        if (left < queue->size &&
            PriorityQueue_Before(queue, &queue->data[left], &queue->data[best]))
        {
            best = left;
        }

        if (right < queue->size &&
            PriorityQueue_Before(queue, &queue->data[right], &queue->data[best]))
        {
            best = right;
        }

        if (best == index)
        {
            break;
        }

        PriorityQueue_Swap(&queue->data[index], &queue->data[best]);

        index = best;
    }

    return true;
}

/* Liest das wichtigste Element ohne Entfernen. */
bool PriorityQueue_Peek(const PriorityQueue *queue, int *value, int *priority)
{
    if (queue == NULL || value == NULL || queue->size == 0)
    {
        return false;
    }

    *value = queue->data[0].value;

    if (priority != NULL)
    {
        *priority = queue->data[0].priority;
    }

    return true;
}

/* true, wenn die Queue leer ist (auch bei NULL). */
bool PriorityQueue_IsEmpty(const PriorityQueue *queue)
{
    return queue == NULL || queue->size == 0;
}

/* Gibt die Anzahl der Elemente zurueck. */
size_t PriorityQueue_GetCount(const PriorityQueue *queue)
{
    return queue == NULL ? 0 : queue->size;
}

/* Leert die Queue, der Speicher bleibt erhalten. */
void PriorityQueue_Clear(PriorityQueue *queue)
{
    if (queue == NULL)
    {
        return;
    }

    queue->size = 0;
    queue->nextOrder = 0;
}

/* Gibt den Speicher frei. */
void PriorityQueue_Free(PriorityQueue *queue)
{
    if (queue == NULL)
    {
        return;
    }

    free(queue->data);

    queue->data = NULL;
    queue->size = 0;
    queue->capacity = 0;
    queue->nextOrder = 0;
}

/* =========================================================
   HASH SET
   ========================================================= */

/* Initialisiert die Menge. */
bool HashSet_Init(HashSet *set, size_t capacity)
{
    if (set == NULL)
    {
        return false;
    }

    return HashTable_Init(&set->table, capacity);
}

/* Fuegt value ein; false, wenn es schon enthalten ist oder bei Fehler. */
bool HashSet_Insert(HashSet *set, int value)
{
    if (set == NULL || HashTable_Contains(&set->table, value))
    {
        return false;
    }

    return HashTable_Insert(&set->table, value, 1);
}

/* true, wenn value enthalten ist. */
bool HashSet_Contains(const HashSet *set, int value)
{
    return set != NULL && HashTable_Contains(&set->table, value);
}

/* Entfernt value. */
bool HashSet_Remove(HashSet *set, int value)
{
    return set != NULL && HashTable_Remove(&set->table, value);
}

/* Gibt die Anzahl der Elemente zurueck. */
size_t HashSet_GetCount(const HashSet *set)
{
    return set == NULL ? 0 : HashTable_GetCount(&set->table);
}

/* Entfernt alle Elemente. */
void HashSet_Clear(HashSet *set)
{
    if (set != NULL)
    {
        HashTable_Clear(&set->table);
    }
}

/* Gibt den Speicher frei. */
void HashSet_Free(HashSet *set)
{
    if (set != NULL)
    {
        HashTable_Free(&set->table);
    }
}

/* =========================================================
   DOUBLY LINKED LIST
   ========================================================= */

/* Interner Helfer: liefert den Knoten an Position index und startet vom naeheren Ende. */
static DoublyLinkedListNode *DoublyLinkedList_NodeAt(const DoublyLinkedList *list, size_t index)
{
    DoublyLinkedListNode *current;

    if (index < list->size / 2)
    {
        current = list->head;

        for (size_t i = 0; i < index; i++)
        {
            current = current->next;
        }
    }
    else
    {
        current = list->tail;

        for (size_t i = list->size - 1; i > index; i--)
        {
            current = current->prev;
        }
    }

    return current;
}

/* Initialisiert eine leere Liste. */
void DoublyLinkedList_Init(DoublyLinkedList *list)
{
    if (list == NULL)
    {
        return;
    }

    list->head = NULL;
    list->tail = NULL;
    list->size = 0;
}

/* Fuegt value vorn ein. */
bool DoublyLinkedList_PushFront(DoublyLinkedList *list, int value)
{
    if (list == NULL)
    {
        return false;
    }

    DoublyLinkedListNode *node = malloc(sizeof(DoublyLinkedListNode));

    if (node == NULL)
    {
        return false;
    }

    node->value = value;
    node->prev = NULL;
    node->next = list->head;

    if (list->head != NULL)
    {
        list->head->prev = node;
    }
    else
    {
        list->tail = node;
    }

    list->head = node;
    list->size++;

    return true;
}

/* Fuegt value hinten ein. */
bool DoublyLinkedList_PushBack(DoublyLinkedList *list, int value)
{
    if (list == NULL)
    {
        return false;
    }

    DoublyLinkedListNode *node = malloc(sizeof(DoublyLinkedListNode));

    if (node == NULL)
    {
        return false;
    }

    node->value = value;
    node->prev = list->tail;
    node->next = NULL;

    if (list->tail != NULL)
    {
        list->tail->next = node;
    }
    else
    {
        list->head = node;
    }

    list->tail = node;
    list->size++;

    return true;
}

/* Fuegt value an Position index ein. */
bool DoublyLinkedList_Insert(DoublyLinkedList *list, size_t index, int value)
{
    if (list == NULL || index > list->size)
    {
        return false;
    }

    if (index == 0)
    {
        return DoublyLinkedList_PushFront(list, value);
    }

    if (index == list->size)
    {
        return DoublyLinkedList_PushBack(list, value);
    }

    DoublyLinkedListNode *node = malloc(sizeof(DoublyLinkedListNode));

    if (node == NULL)
    {
        return false;
    }

    DoublyLinkedListNode *current = DoublyLinkedList_NodeAt(list, index);

    node->value = value;
    node->prev = current->prev;
    node->next = current;

    current->prev->next = node;
    current->prev = node;

    list->size++;

    return true;
}

/* Entfernt das Element an Position index. */
bool DoublyLinkedList_Remove(DoublyLinkedList *list, size_t index)
{
    if (list == NULL || index >= list->size)
    {
        return false;
    }

    DoublyLinkedListNode *current = DoublyLinkedList_NodeAt(list, index);

    if (current->prev != NULL)
    {
        current->prev->next = current->next;
    }
    else
    {
        list->head = current->next;
    }

    if (current->next != NULL)
    {
        current->next->prev = current->prev;
    }
    else
    {
        list->tail = current->prev;
    }

    free(current);
    list->size--;

    return true;
}

/* Ueberschreibt das Element an Position index. */
bool DoublyLinkedList_Set(DoublyLinkedList *list, size_t index, int value)
{
    if (list == NULL || index >= list->size)
    {
        return false;
    }

    DoublyLinkedList_NodeAt(list, index)->value = value;

    return true;
}

/* Liest das Element an Position index. */
bool DoublyLinkedList_Get(const DoublyLinkedList *list, size_t index, int *value)
{
    if (list == NULL || value == NULL || index >= list->size)
    {
        return false;
    }

    *value = DoublyLinkedList_NodeAt(list, index)->value;

    return true;
}

/* Sucht den Wert und gibt seinen Index zurueck, sonst -1. */
ptrdiff_t DoublyLinkedList_IndexOf(const DoublyLinkedList *list, int value)
{
    if (list == NULL)
    {
        return -1;
    }

    const DoublyLinkedListNode *current = list->head;
    ptrdiff_t index = 0;

    while (current != NULL)
    {
        if (current->value == value)
        {
            return index;
        }

        current = current->next;
        index++;
    }

    return -1;
}

/* true, wenn der Wert vorkommt. */
bool DoublyLinkedList_Contains(const DoublyLinkedList *list, int value)
{
    return DoublyLinkedList_IndexOf(list, value) != -1;
}

/* Gibt die Anzahl der Elemente zurueck. */
size_t DoublyLinkedList_GetCount(const DoublyLinkedList *list)
{
    return list == NULL ? 0 : list->size;
}

/* Gibt alle Knoten frei. */
void DoublyLinkedList_Clear(DoublyLinkedList *list)
{
    if (list == NULL)
    {
        return;
    }

    DoublyLinkedListNode *current = list->head;

    while (current != NULL)
    {
        DoublyLinkedListNode *next = current->next;

        free(current);

        current = next;
    }

    list->head = NULL;
    list->tail = NULL;
    list->size = 0;
}

/* Gibt alle Knoten frei (wie Clear). */
void DoublyLinkedList_Free(DoublyLinkedList *list)
{
    DoublyLinkedList_Clear(list);
}

/* =========================================================
   RING BUFFER
   ========================================================= */

/* Initialisiert den Puffer; capacity muss > 0 sein. */
bool RingBuffer_Init(RingBuffer *buffer, size_t capacity)
{
    if (buffer == NULL)
    {
        return false;
    }

    buffer->data = NULL;
    buffer->head = 0;
    buffer->tail = 0;
    buffer->count = 0;
    buffer->capacity = 0;

    if (capacity == 0)
    {
        return false;
    }

    bool ok;
    buffer->data = ds_alloc(capacity, sizeof(int), &ok);

    if (!ok)
    {
        return false;
    }

    buffer->capacity = capacity;

    return true;
}

/* Schreibt value ans Ende; false, wenn voll. */
bool RingBuffer_Write(RingBuffer *buffer, int value)
{
    if (buffer == NULL || buffer->data == NULL || buffer->count == buffer->capacity)
    {
        return false;
    }

    buffer->data[buffer->tail] = value;
    buffer->tail = (buffer->tail + 1) % buffer->capacity;
    buffer->count++;

    return true;
}

/* Liest und entfernt das aelteste Element. */
bool RingBuffer_Read(RingBuffer *buffer, int *value)
{
    if (buffer == NULL || buffer->data == NULL || value == NULL || buffer->count == 0)
    {
        return false;
    }

    *value = buffer->data[buffer->head];
    buffer->head = (buffer->head + 1) % buffer->capacity;
    buffer->count--;

    return true;
}

/* Liest das aelteste Element ohne Entfernen. */
bool RingBuffer_Peek(const RingBuffer *buffer, int *value)
{
    if (buffer == NULL || buffer->data == NULL || value == NULL || buffer->count == 0)
    {
        return false;
    }

    *value = buffer->data[buffer->head];

    return true;
}

/* true, wenn der Puffer leer ist (auch bei NULL). */
bool RingBuffer_IsEmpty(const RingBuffer *buffer)
{
    return buffer == NULL || buffer->count == 0;
}

/* true, wenn der Puffer voll ist. */
bool RingBuffer_IsFull(const RingBuffer *buffer)
{
    return buffer != NULL && buffer->count == buffer->capacity;
}

/* Gibt die Anzahl der Elemente zurueck. */
size_t RingBuffer_GetCount(const RingBuffer *buffer)
{
    return buffer == NULL ? 0 : buffer->count;
}

/* Gibt die Kapazitaet zurueck. */
size_t RingBuffer_GetCapacity(const RingBuffer *buffer)
{
    return buffer == NULL ? 0 : buffer->capacity;
}

/* Leert den Puffer. */
void RingBuffer_Clear(RingBuffer *buffer)
{
    if (buffer == NULL)
    {
        return;
    }

    buffer->head = 0;
    buffer->tail = 0;
    buffer->count = 0;
}

/* Gibt den Speicher frei. */
void RingBuffer_Free(RingBuffer *buffer)
{
    if (buffer == NULL)
    {
        return;
    }

    free(buffer->data);

    buffer->data = NULL;
    buffer->head = 0;
    buffer->tail = 0;
    buffer->count = 0;
    buffer->capacity = 0;
}

/* =========================================================
   DEQUE
   ========================================================= */

/* Initialisiert die Deque; capacity muss > 0 sein. */
bool Deque_Init(Deque *deque, size_t capacity)
{
    if (deque == NULL)
    {
        return false;
    }

    deque->data = NULL;
    deque->front = 0;
    deque->rear = 0;
    deque->count = 0;
    deque->capacity = 0;

    if (capacity == 0)
    {
        return false;
    }

    bool ok;
    deque->data = ds_alloc(capacity, sizeof(int), &ok);

    if (!ok)
    {
        return false;
    }

    deque->capacity = capacity;

    return true;
}

/* Fuegt value vorn ein; false, wenn voll. */
bool Deque_PushFront(Deque *deque, int value)
{
    if (deque == NULL || deque->data == NULL || deque->count == deque->capacity)
    {
        return false;
    }

    deque->front = (deque->front + deque->capacity - 1) % deque->capacity;
    deque->data[deque->front] = value;
    deque->count++;

    return true;
}

/* Fuegt value hinten ein; false, wenn voll. */
bool Deque_PushBack(Deque *deque, int value)
{
    if (deque == NULL || deque->data == NULL || deque->count == deque->capacity)
    {
        return false;
    }

    deque->data[deque->rear] = value;
    deque->rear = (deque->rear + 1) % deque->capacity;
    deque->count++;

    return true;
}

/* Entfernt das vordere Element. */
bool Deque_PopFront(Deque *deque, int *value)
{
    if (deque == NULL || deque->data == NULL || value == NULL || deque->count == 0)
    {
        return false;
    }

    *value = deque->data[deque->front];
    deque->front = (deque->front + 1) % deque->capacity;
    deque->count--;

    return true;
}

/* Entfernt das hintere Element. */
bool Deque_PopBack(Deque *deque, int *value)
{
    if (deque == NULL || deque->data == NULL || value == NULL || deque->count == 0)
    {
        return false;
    }

    deque->rear = (deque->rear + deque->capacity - 1) % deque->capacity;
    *value = deque->data[deque->rear];
    deque->count--;

    return true;
}

/* Liest das vordere Element ohne Entfernen. */
bool Deque_PeekFront(const Deque *deque, int *value)
{
    if (deque == NULL || deque->data == NULL || value == NULL || deque->count == 0)
    {
        return false;
    }

    *value = deque->data[deque->front];

    return true;
}

/* Liest das hintere Element ohne Entfernen. */
bool Deque_PeekBack(const Deque *deque, int *value)
{
    if (deque == NULL || deque->data == NULL || value == NULL || deque->count == 0)
    {
        return false;
    }

    *value = deque->data[(deque->rear + deque->capacity - 1) % deque->capacity];

    return true;
}

/* true, wenn die Deque leer ist (auch bei NULL). */
bool Deque_IsEmpty(const Deque *deque)
{
    return deque == NULL || deque->count == 0;
}

/* true, wenn die Deque voll ist. */
bool Deque_IsFull(const Deque *deque)
{
    return deque != NULL && deque->count == deque->capacity;
}

/* Gibt die Anzahl der Elemente zurueck. */
size_t Deque_GetCount(const Deque *deque)
{
    return deque == NULL ? 0 : deque->count;
}

/* Leert die Deque. */
void Deque_Clear(Deque *deque)
{
    if (deque == NULL)
    {
        return;
    }

    deque->front = 0;
    deque->rear = 0;
    deque->count = 0;
}

/* Gibt den Speicher frei. */
void Deque_Free(Deque *deque)
{
    if (deque == NULL)
    {
        return;
    }

    free(deque->data);

    deque->data = NULL;
    deque->front = 0;
    deque->rear = 0;
    deque->count = 0;
    deque->capacity = 0;
}

/* =========================================================
   TREE
   ========================================================= */

/* Interner Helfer: erzeugt einen einzelnen Knoten. */
static TreeNode *Tree_CreateNode(int value)
{
    TreeNode *node = malloc(sizeof(TreeNode));

    if (node == NULL)
    {
        return NULL;
    }

    node->value = value;
    node->parent = NULL;
    node->children = NULL;
    node->childCount = 0;
    node->childCapacity = 0;

    return node;
}

/* Interner Helfer: true, wenn node zu diesem Baum gehoert (Weg nach oben, O(Tiefe)). */
static bool Tree_Belongs(const Tree *tree, const TreeNode *node)
{
    if (tree == NULL || tree->root == NULL || node == NULL)
    {
        return false;
    }

    while (node->parent != NULL)
    {
        node = node->parent;
    }

    return node == tree->root;
}

/* Interner Helfer: gibt node samt Unterbaum iterativ frei (ohne Rekursion) und
   liefert die Anzahl der freigegebenen Knoten. node muss bereits abgehaengt sein. */
static size_t Tree_FreeSubtree(TreeNode *node)
{
    size_t freed = 0;
    TreeNode *current = node;

    while (current != NULL)
    {
        if (current->childCount > 0)
        {
            current = current->children[current->childCount - 1];
            continue;
        }

        TreeNode *parent = (current == node) ? NULL : current->parent;

        if (parent != NULL)
        {
            parent->childCount--;
        }

        free(current->children);
        free(current);
        freed++;

        current = parent;
    }

    return freed;
}

/* Initialisiert einen leeren Baum. */
void Tree_Init(Tree *tree)
{
    if (tree == NULL)
    {
        return;
    }

    tree->root = NULL;
    tree->size = 0;
}

/* Fuegt ein Kind unter parent ein (parent == NULL: Wurzel) und gibt den neuen Knoten zurueck. */
TreeNode *Tree_AddChild(Tree *tree, TreeNode *parent, int value)
{
    if (tree == NULL)
    {
        return NULL;
    }

    if (parent == NULL)
    {
        if (tree->root != NULL)
        {
            return NULL;
        }

        TreeNode *root = Tree_CreateNode(value);

        if (root == NULL)
        {
            return NULL;
        }

        tree->root = root;
        tree->size = 1;

        return root;
    }

    if (!Tree_Belongs(tree, parent))
    {
        return NULL;
    }

    if (parent->childCount == parent->childCapacity)
    {
        size_t newCapacity = parent->childCapacity == 0 ? 2 : parent->childCapacity * 2;

        if (parent->childCapacity > SIZE_MAX / 2 ||
            newCapacity > SIZE_MAX / sizeof(TreeNode *))
        {
            return NULL;
        }

        TreeNode **temp = realloc(parent->children, newCapacity * sizeof(TreeNode *));

        if (temp == NULL)
        {
            return NULL;
        }

        parent->children = temp;
        parent->childCapacity = newCapacity;
    }

    TreeNode *child = Tree_CreateNode(value);

    if (child == NULL)
    {
        return NULL;
    }

    child->parent = parent;
    parent->children[parent->childCount] = child;
    parent->childCount++;
    tree->size++;

    return child;
}

/* Entfernt node samt Unterbaum. */
bool Tree_Remove(Tree *tree, TreeNode *node)
{
    if (!Tree_Belongs(tree, node))
    {
        return false;
    }

    if (node == tree->root)
    {
        Tree_Clear(tree);
        return true;
    }

    TreeNode *parent = node->parent;
    size_t index = 0;

    while (index < parent->childCount && parent->children[index] != node)
    {
        index++;
    }

    if (index == parent->childCount)
    {
        return false;
    }

    memmove(&parent->children[index],
            &parent->children[index + 1],
            (parent->childCount - index - 1) * sizeof(TreeNode *));

    parent->childCount--;
    node->parent = NULL;

    tree->size -= Tree_FreeSubtree(node);

    return true;
}

/* Sucht den ersten Knoten mit diesem Wert per Tiefensuche (iterativ). NULL, wenn nicht gefunden. */
TreeNode *Tree_Find(const Tree *tree, int value)
{
    if (tree == NULL || tree->root == NULL)
    {
        return NULL;
    }

    size_t capacity = 16;
    size_t top = 0;
    TreeNode **stack = malloc(capacity * sizeof(TreeNode *));
    TreeNode *found = NULL;

    if (stack == NULL)
    {
        return NULL;
    }

    stack[top++] = tree->root;

    while (top > 0)
    {
        TreeNode *node = stack[--top];

        if (node->value == value)
        {
            found = node;
            break;
        }

        for (size_t i = node->childCount; i > 0; i--)
        {
            if (top == capacity)
            {
                if (capacity > SIZE_MAX / 2 / sizeof(TreeNode *))
                {
                    free(stack);
                    return NULL;
                }

                TreeNode **temp = realloc(stack, capacity * 2 * sizeof(TreeNode *));

                if (temp == NULL)
                {
                    free(stack);
                    return NULL;
                }

                stack = temp;
                capacity *= 2;
            }

            stack[top++] = node->children[i - 1];
        }
    }

    free(stack);

    return found;
}

/* Gibt den Elternknoten zurueck. */
TreeNode *Tree_GetParent(const TreeNode *node)
{
    return node == NULL ? NULL : node->parent;
}

/* Gibt das Kind an Position index zurueck. */
TreeNode *Tree_GetChild(const TreeNode *node, size_t index)
{
    if (node == NULL || index >= node->childCount)
    {
        return NULL;
    }

    return node->children[index];
}

/* Gibt die Anzahl der direkten Kinder zurueck. */
size_t Tree_GetChildCount(const TreeNode *node)
{
    return node == NULL ? 0 : node->childCount;
}

/* Gibt die Gesamtzahl aller Knoten zurueck. */
size_t Tree_GetSize(const Tree *tree)
{
    return tree == NULL ? 0 : tree->size;
}

/* true, wenn der Baum leer ist (auch bei NULL). */
bool Tree_IsEmpty(const Tree *tree)
{
    return tree == NULL || tree->root == NULL;
}

/* true, wenn node keinen Elternknoten hat. */
bool Tree_IsRoot(const TreeNode *node)
{
    return node != NULL && node->parent == NULL;
}

/* true, wenn node keine Kinder hat. */
bool Tree_IsLeaf(const TreeNode *node)
{
    return node != NULL && node->childCount == 0;
}

/* Entfernt alle Knoten. */
void Tree_Clear(Tree *tree)
{
    if (tree == NULL)
    {
        return;
    }

    if (tree->root != NULL)
    {
        Tree_FreeSubtree(tree->root);
    }

    tree->root = NULL;
    tree->size = 0;
}

/* Gibt den ganzen Baum frei (wie Clear). */
void Tree_Free(Tree *tree)
{
    Tree_Clear(tree);
}

/* =========================================================
   FLAT TREE
   ========================================================= */

/* Interner Helfer: prueft, ob index ein gueltiger Knotenindex ist. */
static bool FlatTree_IsValidIndex(const FlatTree *tree, ptrdiff_t index)
{
    return tree != NULL && tree->nodes != NULL &&
           index >= 0 && (size_t)index < tree->size;
}

/* Interner Helfer: haengt den Knoten aus der Kinderliste seines Elternknotens aus. */
static void FlatTree_Unlink(FlatTree *tree, ptrdiff_t index)
{
    FlatTreeNode *node = &tree->nodes[index];
    FlatTreeNode *parent = &tree->nodes[node->parentIndex];
    ptrdiff_t next = node->nextSiblingIndex;

    if (parent->firstChildIndex == index)
    {
        parent->firstChildIndex = next;

        if (parent->lastChildIndex == index)
        {
            parent->lastChildIndex = FLATTREE_NONE;
        }
    }
    else
    {
        ptrdiff_t previous = parent->firstChildIndex;

        while (tree->nodes[previous].nextSiblingIndex != index)
        {
            previous = tree->nodes[previous].nextSiblingIndex;
        }

        tree->nodes[previous].nextSiblingIndex = next;

        if (parent->lastChildIndex == index)
        {
            parent->lastChildIndex = previous;
        }
    }
}

/* Initialisiert einen leeren Baum. */
void FlatTree_Init(FlatTree *tree)
{
    if (tree == NULL)
    {
        return;
    }

    tree->nodes = NULL;
    tree->size = 0;
    tree->capacity = 0;
    tree->rootIndex = FLATTREE_NONE;
}

/* Fuegt einen Knoten ein und gibt seinen Index zurueck (-1 bei Fehler). */
ptrdiff_t FlatTree_AddNode(FlatTree *tree, ptrdiff_t parentIndex, int value)
{
    if (tree == NULL)
    {
        return -1;
    }

    if (parentIndex == FLATTREE_NONE)
    {
        if (tree->rootIndex != FLATTREE_NONE)
        {
            return -1;
        }
    }
    else if (!FlatTree_IsValidIndex(tree, parentIndex))
    {
        return -1;
    }

    if (tree->size == tree->capacity)
    {
        void *temp = ds_grow(tree->nodes, &tree->capacity, DS_GROWTH_DOUBLE, sizeof(FlatTreeNode));

        if (temp == NULL)
        {
            return -1;
        }

        tree->nodes = temp;
    }

    if (tree->size > (size_t)PTRDIFF_MAX)
    {
        return -1;
    }

    ptrdiff_t newIndex = (ptrdiff_t)tree->size;
    FlatTreeNode *node = &tree->nodes[newIndex];

    node->value = value;
    node->parentIndex = parentIndex;
    node->firstChildIndex = FLATTREE_NONE;
    node->lastChildIndex = FLATTREE_NONE;
    node->nextSiblingIndex = FLATTREE_NONE;

    if (parentIndex == FLATTREE_NONE)
    {
        tree->rootIndex = newIndex;
    }
    else
    {
        FlatTreeNode *parent = &tree->nodes[parentIndex];

        if (parent->firstChildIndex == FLATTREE_NONE)
        {
            parent->firstChildIndex = newIndex;
        }
        else
        {
            tree->nodes[parent->lastChildIndex].nextSiblingIndex = newIndex;
        }

        parent->lastChildIndex = newIndex;
    }

    tree->size++;

    return newIndex;
}

/* Entfernt den Knoten samt Unterbaum und komprimiert das Array (Indizes koennen sich aendern).
   Kinder haben immer einen groesseren Index als ihr Elternknoten, das nutzt die Markierung. */
bool FlatTree_Remove(FlatTree *tree, ptrdiff_t index)
{
    if (!FlatTree_IsValidIndex(tree, index))
    {
        return false;
    }

    if (index == tree->rootIndex)
    {
        FlatTree_Clear(tree);
        return true;
    }

    size_t oldSize = tree->size;

    if (oldSize > SIZE_MAX / sizeof(ptrdiff_t))
    {
        return false;
    }

    /* map[i] == -1: Knoten wird entfernt, sonst spaeter der neue Index. */
    ptrdiff_t *map = calloc(oldSize, sizeof(ptrdiff_t));

    if (map == NULL)
    {
        return false;
    }

    FlatTree_Unlink(tree, index);

    map[index] = -1;

    for (size_t i = (size_t)index + 1; i < oldSize; i++)
    {
        ptrdiff_t parent = tree->nodes[i].parentIndex;

        if (parent != FLATTREE_NONE && map[parent] == -1)
        {
            map[i] = -1;
        }
    }

    size_t newSize = 0;

    for (size_t i = 0; i < oldSize; i++)
    {
        if (map[i] != -1)
        {
            map[i] = (ptrdiff_t)newSize;
            newSize++;
        }
    }

    for (size_t i = 0; i < oldSize; i++)
    {
        if (map[i] != -1)
        {
            tree->nodes[map[i]] = tree->nodes[i];
        }
    }

    for (size_t i = 0; i < newSize; i++)
    {
        FlatTreeNode *node = &tree->nodes[i];

        if (node->parentIndex != FLATTREE_NONE)
        {
            node->parentIndex = map[node->parentIndex];
        }

        if (node->firstChildIndex != FLATTREE_NONE)
        {
            node->firstChildIndex = map[node->firstChildIndex];
        }

        if (node->lastChildIndex != FLATTREE_NONE)
        {
            node->lastChildIndex = map[node->lastChildIndex];
        }

        if (node->nextSiblingIndex != FLATTREE_NONE)
        {
            node->nextSiblingIndex = map[node->nextSiblingIndex];
        }
    }

    tree->rootIndex = map[tree->rootIndex];
    tree->size = newSize;

    free(map);

    return true;
}

/* Sucht den ersten Knoten mit diesem Wert. */
ptrdiff_t FlatTree_Find(const FlatTree *tree, int value)
{
    if (tree == NULL || tree->nodes == NULL)
    {
        return -1;
    }

    for (size_t i = 0; i < tree->size; i++)
    {
        if (tree->nodes[i].value == value)
        {
            return (ptrdiff_t)i;
        }
    }

    return -1;
}

/* Gibt den Elternindex zurueck. */
ptrdiff_t FlatTree_GetParent(const FlatTree *tree, ptrdiff_t index)
{
    return FlatTree_IsValidIndex(tree, index) ? tree->nodes[index].parentIndex : -1;
}

/* Gibt den Index des ersten Kindes zurueck. */
ptrdiff_t FlatTree_GetFirstChild(const FlatTree *tree, ptrdiff_t index)
{
    return FlatTree_IsValidIndex(tree, index) ? tree->nodes[index].firstChildIndex : -1;
}

/* Gibt den Index des naechsten Geschwisters zurueck. */
ptrdiff_t FlatTree_GetNextSibling(const FlatTree *tree, ptrdiff_t index)
{
    return FlatTree_IsValidIndex(tree, index) ? tree->nodes[index].nextSiblingIndex : -1;
}

/* Zaehlt die direkten Kinder. */
ptrdiff_t FlatTree_GetChildCount(const FlatTree *tree, ptrdiff_t index)
{
    if (!FlatTree_IsValidIndex(tree, index))
    {
        return -1;
    }

    ptrdiff_t count = 0;
    ptrdiff_t child = tree->nodes[index].firstChildIndex;

    while (child != FLATTREE_NONE)
    {
        count++;
        child = tree->nodes[child].nextSiblingIndex;
    }

    return count;
}

/* Gibt die Anzahl aller Knoten zurueck. */
size_t FlatTree_GetSize(const FlatTree *tree)
{
    return tree == NULL ? 0 : tree->size;
}

/* true, wenn der Baum leer ist (auch bei NULL). */
bool FlatTree_IsEmpty(const FlatTree *tree)
{
    return tree == NULL || tree->size == 0;
}

/* true, wenn index die Wurzel ist. */
bool FlatTree_IsRoot(const FlatTree *tree, ptrdiff_t index)
{
    return FlatTree_IsValidIndex(tree, index) && index == tree->rootIndex;
}

/* true, wenn der Knoten keine Kinder hat. */
bool FlatTree_IsLeaf(const FlatTree *tree, ptrdiff_t index)
{
    return FlatTree_IsValidIndex(tree, index) &&
           tree->nodes[index].firstChildIndex == FLATTREE_NONE;
}

/* Entfernt alle Knoten, der Speicher bleibt erhalten. */
void FlatTree_Clear(FlatTree *tree)
{
    if (tree == NULL)
    {
        return;
    }

    tree->size = 0;
    tree->rootIndex = FLATTREE_NONE;
}

/* Gibt den Speicher frei. */
void FlatTree_Free(FlatTree *tree)
{
    if (tree == NULL)
    {
        return;
    }

    free(tree->nodes);

    tree->nodes = NULL;
    tree->size = 0;
    tree->capacity = 0;
    tree->rootIndex = FLATTREE_NONE;
}

/* =========================================================
   BINARY TREE
   ========================================================= */

/* Interner Helfer: zaehlt die Knoten eines Unterbaums. */
static size_t BinaryTree_CountNodes(const BinaryTreeNode *node)
{
    if (node == NULL)
    {
        return 0;
    }

    return 1 + BinaryTree_CountNodes(node->left) + BinaryTree_CountNodes(node->right);
}

/* Interner Helfer: berechnet die Hoehe eines Unterbaums. */
static size_t BinaryTree_NodeHeight(const BinaryTreeNode *node)
{
    if (node == NULL)
    {
        return 0;
    }

    size_t left = BinaryTree_NodeHeight(node->left);
    size_t right = BinaryTree_NodeHeight(node->right);

    return (left > right ? left : right) + 1;
}

/* Interner Helfer: sucht einen Wert in einem Unterbaum. */
static bool BinaryTree_ContainsValue(const BinaryTreeNode *node, int value)
{
    if (node == NULL)
    {
        return false;
    }

    return node->value == value ||
           BinaryTree_ContainsValue(node->left, value) ||
           BinaryTree_ContainsValue(node->right, value);
}

/* Interner Helfer: true, wenn node zu diesem Baum gehoert (Weg nach oben, O(Tiefe)). */
static bool BinaryTree_Belongs(const BinaryTree *tree, const BinaryTreeNode *node)
{
    if (tree == NULL || tree->root == NULL || node == NULL)
    {
        return false;
    }

    while (node->parent != NULL)
    {
        node = node->parent;
    }

    return node == tree->root;
}

/* Interner Helfer: besucht Wurzel, links, rechts. */
static void BinaryTree_WalkPreorder(const BinaryTreeNode *node,
                                    BinaryTreeVisitFn visit,
                                    void *context)
{
    if (node == NULL)
    {
        return;
    }

    visit(node->value, context);
    BinaryTree_WalkPreorder(node->left, visit, context);
    BinaryTree_WalkPreorder(node->right, visit, context);
}

/* Interner Helfer: besucht links, Wurzel, rechts. */
static void BinaryTree_WalkInorder(const BinaryTreeNode *node,
                                   BinaryTreeVisitFn visit,
                                   void *context)
{
    if (node == NULL)
    {
        return;
    }

    BinaryTree_WalkInorder(node->left, visit, context);
    visit(node->value, context);
    BinaryTree_WalkInorder(node->right, visit, context);
}

/* Interner Helfer: besucht links, rechts, Wurzel. */
static void BinaryTree_WalkPostorder(const BinaryTreeNode *node,
                                     BinaryTreeVisitFn visit,
                                     void *context)
{
    if (node == NULL)
    {
        return;
    }

    BinaryTree_WalkPostorder(node->left, visit, context);
    BinaryTree_WalkPostorder(node->right, visit, context);
    visit(node->value, context);
}

/* Initialisiert einen leeren Baum. */
bool BinaryTree_Init(BinaryTree *tree)
{
    if (tree == NULL)
    {
        return false;
    }

    tree->root = NULL;
    tree->size = 0;

    return true;
}

/* Erzeugt einen einzelnen, unverbundenen Knoten. */
BinaryTreeNode *BinaryTree_CreateNode(int value)
{
    BinaryTreeNode *node = malloc(sizeof(BinaryTreeNode));

    if (node == NULL)
    {
        return NULL;
    }

    node->value = value;
    node->parent = NULL;
    node->left = NULL;
    node->right = NULL;

    return node;
}

/* Setzt node als Wurzel des leeren Baums. */
bool BinaryTree_SetRoot(BinaryTree *tree, BinaryTreeNode *node)
{
    if (tree == NULL || node == NULL || tree->root != NULL || node->parent != NULL)
    {
        return false;
    }

    tree->root = node;
    tree->size = BinaryTree_CountNodes(node);

    return true;
}

/* Interner Helfer: gemeinsame Pruefungen fuer SetLeft und SetRight. */
static bool BinaryTree_CanAttach(const BinaryTree *tree,
                                 const BinaryTreeNode *parent,
                                 const BinaryTreeNode *child,
                                 size_t *count)
{
    if (tree == NULL || parent == NULL || child == NULL)
    {
        return false;
    }

    /* child muss frei sein und darf nicht schon die Wurzel sein (das waere ein Zyklus). */
    if (child->parent != NULL || child == tree->root)
    {
        return false;
    }

    if (!BinaryTree_Belongs(tree, parent))
    {
        return false;
    }

    *count = BinaryTree_CountNodes(child);

    return *count <= SIZE_MAX - tree->size;
}

/* Haengt child als linkes Kind an parent. */
bool BinaryTree_SetLeft(BinaryTree *tree, BinaryTreeNode *parent, BinaryTreeNode *child)
{
    size_t count;

    if (!BinaryTree_CanAttach(tree, parent, child, &count) || parent->left != NULL)
    {
        return false;
    }

    parent->left = child;
    child->parent = parent;
    tree->size += count;

    return true;
}

/* Haengt child als rechtes Kind an parent. */
bool BinaryTree_SetRight(BinaryTree *tree, BinaryTreeNode *parent, BinaryTreeNode *child)
{
    size_t count;

    if (!BinaryTree_CanAttach(tree, parent, child, &count) || parent->right != NULL)
    {
        return false;
    }

    parent->right = child;
    child->parent = parent;
    tree->size += count;

    return true;
}

/* Gibt das linke Kind zurueck. */
BinaryTreeNode *BinaryTree_GetLeft(const BinaryTreeNode *node)
{
    return node == NULL ? NULL : node->left;
}

/* Gibt das rechte Kind zurueck. */
BinaryTreeNode *BinaryTree_GetRight(const BinaryTreeNode *node)
{
    return node == NULL ? NULL : node->right;
}

/* true, wenn der Wert irgendwo im Baum vorkommt. */
bool BinaryTree_Contains(const BinaryTree *tree, int value)
{
    return tree != NULL && BinaryTree_ContainsValue(tree->root, value);
}

/* Gibt die Anzahl aller Knoten zurueck. */
size_t BinaryTree_Count(const BinaryTree *tree)
{
    return tree == NULL ? 0 : tree->size;
}

/* Gibt die Hoehe des Baums zurueck. */
size_t BinaryTree_Height(const BinaryTree *tree)
{
    return tree == NULL ? 0 : BinaryTree_NodeHeight(tree->root);
}

/* true, wenn der Baum leer ist (auch bei NULL). */
bool BinaryTree_IsEmpty(const BinaryTree *tree)
{
    return tree == NULL || tree->root == NULL;
}

/* Besucht alle Werte: Wurzel, links, rechts. */
void BinaryTree_Preorder(const BinaryTree *tree, BinaryTreeVisitFn visit, void *context)
{
    if (tree != NULL && visit != NULL)
    {
        BinaryTree_WalkPreorder(tree->root, visit, context);
    }
}

/* Besucht alle Werte: links, Wurzel, rechts. */
void BinaryTree_Inorder(const BinaryTree *tree, BinaryTreeVisitFn visit, void *context)
{
    if (tree != NULL && visit != NULL)
    {
        BinaryTree_WalkInorder(tree->root, visit, context);
    }
}

/* Besucht alle Werte: links, rechts, Wurzel. */
void BinaryTree_Postorder(const BinaryTree *tree, BinaryTreeVisitFn visit, void *context)
{
    if (tree != NULL && visit != NULL)
    {
        BinaryTree_WalkPostorder(tree->root, visit, context);
    }
}

/* Gibt alle Knoten iterativ frei (kein Stack-Ueberlauf bei sehr tiefen Baeumen). */
void BinaryTree_Clear(BinaryTree *tree)
{
    if (tree == NULL)
    {
        return;
    }

    BinaryTreeNode *current = tree->root;

    while (current != NULL)
    {
        if (current->left != NULL)
        {
            current = current->left;
        }
        else if (current->right != NULL)
        {
            current = current->right;
        }
        else
        {
            BinaryTreeNode *parent = current->parent;

            if (parent != NULL)
            {
                if (parent->left == current)
                {
                    parent->left = NULL;
                }
                else
                {
                    parent->right = NULL;
                }
            }

            free(current);

            current = parent;
        }
    }

    tree->root = NULL;
    tree->size = 0;
}

/* Gibt den ganzen Baum frei (wie Clear). */
void BinaryTree_Free(BinaryTree *tree)
{
    BinaryTree_Clear(tree);
}

/* =========================================================
   BLOOM FILTER
   ========================================================= */

/* Interner Helfer: erste Hashfunktion (Bit-Mischer). */
static uint32_t BloomFilter_Hash1(int value)
{
    uint32_t hash = (uint32_t)value;

    hash ^= hash >> 16;
    hash *= 0x7feb352dU;
    hash ^= hash >> 15;
    hash *= 0x846ca68bU;
    hash ^= hash >> 16;

    return hash;
}

/* Interner Helfer: zweite Hashfunktion (immer ungerade). */
static uint32_t BloomFilter_Hash2(int value)
{
    uint32_t hash = (uint32_t)value;

    hash ^= hash >> 16;
    hash *= 0x85ebca6bU;
    hash ^= hash >> 13;
    hash *= 0xc2b2ae35U;
    hash ^= hash >> 16;

    return hash | 1U;
}

/* Interner Helfer: Bitposition fuer die i-te Hashfunktion (Double Hashing). */
static size_t BloomFilter_BitIndex(const BloomFilter *filter, int value, size_t i)
{
    uint64_t combined = (uint64_t)BloomFilter_Hash1(value) +
                        (uint64_t)i * (uint64_t)BloomFilter_Hash2(value);

    return (size_t)(combined % (uint64_t)filter->bit_count);
}

/* Initialisiert den Filter; bei Fehler bleibt er leer und Free ist sicher. */
bool BloomFilter_Init(BloomFilter *filter, size_t bit_count, size_t hash_count)
{
    if (filter == NULL)
    {
        return false;
    }

    filter->bits = NULL;
    filter->bit_count = 0;
    filter->hash_count = 0;
    filter->item_count = 0;

    if (bit_count == 0 || hash_count == 0)
    {
        return false;
    }

    size_t byte_count = bit_count / 8 + (bit_count % 8 != 0 ? 1 : 0);

    filter->bits = calloc(byte_count, sizeof(unsigned char));

    if (filter->bits == NULL)
    {
        return false;
    }

    filter->bit_count = bit_count;
    filter->hash_count = hash_count;

    return true;
}

/* Fuegt value hinzu, indem alle zugehoerigen Bits gesetzt werden. */
bool BloomFilter_Add(BloomFilter *filter, int value)
{
    if (filter == NULL || filter->bits == NULL)
    {
        return false;
    }

    for (size_t i = 0; i < filter->hash_count; i++)
    {
        size_t bit = BloomFilter_BitIndex(filter, value, i);

        filter->bits[bit / 8] |= (unsigned char)(1U << (bit % 8));
    }

    filter->item_count++;

    return true;
}

/* false = sicher nicht enthalten, true = vielleicht enthalten. */
bool BloomFilter_MightContain(const BloomFilter *filter, int value)
{
    if (filter == NULL || filter->bits == NULL)
    {
        return false;
    }

    for (size_t i = 0; i < filter->hash_count; i++)
    {
        size_t bit = BloomFilter_BitIndex(filter, value, i);

        if ((filter->bits[bit / 8] & (unsigned char)(1U << (bit % 8))) == 0)
        {
            return false;
        }
    }

    return true;
}

/* Gibt die Anzahl der Bits zurueck. */
size_t BloomFilter_GetBitCount(const BloomFilter *filter)
{
    return filter == NULL ? 0 : filter->bit_count;
}

/* Gibt die Anzahl der Hashfunktionen zurueck. */
size_t BloomFilter_GetHashCount(const BloomFilter *filter)
{
    return filter == NULL ? 0 : filter->hash_count;
}

/* Gibt die Anzahl der hinzugefuegten Elemente zurueck. */
size_t BloomFilter_GetItemCount(const BloomFilter *filter)
{
    return filter == NULL ? 0 : filter->item_count;
}

/* Setzt alle Bits zurueck. */
void BloomFilter_Clear(BloomFilter *filter)
{
    if (filter == NULL || filter->bits == NULL)
    {
        return;
    }

    size_t byte_count = filter->bit_count / 8 + (filter->bit_count % 8 != 0 ? 1 : 0);

    memset(filter->bits, 0, byte_count);

    filter->item_count = 0;
}

/* Gibt den Speicher frei. */
void BloomFilter_Free(BloomFilter *filter)
{
    if (filter == NULL)
    {
        return;
    }

    free(filter->bits);

    filter->bits = NULL;
    filter->bit_count = 0;
    filter->hash_count = 0;
    filter->item_count = 0;
}

/* ======================================================================
   Datentyp long  (Namensendung "Long")
   ====================================================================== */

/* =========================================================
   DYNAMIC ARRAY
   ========================================================= */

/* Initialisiert das Array; bei Fehler bleibt es in einem gueltigen, leeren Zustand. */
bool DynamicArrayLong_Init(DynamicArrayLong *array, size_t capacity, DsGrowth growth)
{
    if (array == NULL)
    {
        return false;
    }

    array->data = NULL;
    array->count = 0;
    array->capacity = 0;
    array->growth = DS_GROWTH_DOUBLE;

    if (!ds_growth_valid(growth))
    {
        return false;
    }

    bool ok;
    array->data = ds_alloc(capacity, sizeof(long), &ok);

    if (!ok)
    {
        return false;
    }

    array->capacity = capacity;
    array->growth = growth;

    return true;
}

/* Interner Helfer: sorgt dafuer, dass mindestens ein Platz frei ist. */
static bool DynamicArrayLong_EnsureSpace(DynamicArrayLong *array)
{
    if (array->count < array->capacity)
    {
        return true;
    }

    void *temp = ds_grow(array->data, &array->capacity, array->growth, sizeof(long));

    if (temp == NULL)
    {
        return false;
    }

    array->data = temp;

    return true;
}

/* Haengt value am Ende an. */
bool DynamicArrayLong_Push(DynamicArrayLong *array, long value)
{
    if (array == NULL || !DynamicArrayLong_EnsureSpace(array))
    {
        return false;
    }

    array->data[array->count] = value;
    array->count++;

    return true;
}

/* Entfernt das letzte Element und liefert es in *value. */
bool DynamicArrayLong_Pop(DynamicArrayLong *array, long *value)
{
    if (array == NULL || value == NULL || array->count == 0)
    {
        return false;
    }

    array->count--;
    *value = array->data[array->count];

    return true;
}

/* Fuegt value an Position index ein und verschiebt die Folgeelemente. */
bool DynamicArrayLong_Insert(DynamicArrayLong *array, size_t index, long value)
{
    if (array == NULL || index > array->count || !DynamicArrayLong_EnsureSpace(array))
    {
        return false;
    }

    if (index < array->count)
    {
        memmove(&array->data[index + 1],
                &array->data[index],
                (array->count - index) * sizeof(long));
    }

    array->data[index] = value;
    array->count++;

    return true;
}

/* Entfernt das Element an Position index und schliesst die Luecke. */
bool DynamicArrayLong_Remove(DynamicArrayLong *array, size_t index)
{
    if (array == NULL || index >= array->count)
    {
        return false;
    }

    memmove(&array->data[index],
            &array->data[index + 1],
            (array->count - index - 1) * sizeof(long));

    array->count--;

    return true;
}

/* Liest das Element an Position index. */
bool DynamicArrayLong_Get(const DynamicArrayLong *array, size_t index, long *value)
{
    if (array == NULL || value == NULL || index >= array->count)
    {
        return false;
    }

    *value = array->data[index];

    return true;
}

/* Ueberschreibt das Element an Position index. */
bool DynamicArrayLong_Set(DynamicArrayLong *array, size_t index, long value)
{
    if (array == NULL || index >= array->count)
    {
        return false;
    }

    array->data[index] = value;

    return true;
}

/* Gibt die Anzahl der Elemente zurueck. */
size_t DynamicArrayLong_GetCount(const DynamicArrayLong *array)
{
    return array == NULL ? 0 : array->count;
}

/* Gibt die Kapazitaet zurueck. */
size_t DynamicArrayLong_GetCapacity(const DynamicArrayLong *array)
{
    return array == NULL ? 0 : array->capacity;
}

/* Setzt die Elementanzahl auf 0, der Speicher bleibt erhalten. */
void DynamicArrayLong_Clear(DynamicArrayLong *array)
{
    if (array != NULL)
    {
        array->count = 0;
    }
}

/* Gibt den Speicher frei und setzt die Struktur zurueck. */
void DynamicArrayLong_Free(DynamicArrayLong *array)
{
    if (array == NULL)
    {
        return;
    }

    free(array->data);

    array->data = NULL;
    array->count = 0;
    array->capacity = 0;
}

/* =========================================================
   LINKED LIST
   ========================================================= */

/* Interner Helfer: legt einen neuen Knoten an. */
static LinkedListNodeLong *LinkedListLong_NewNode(long value)
{
    LinkedListNodeLong *node = malloc(sizeof(LinkedListNodeLong));

    if (node == NULL)
    {
        return NULL;
    }

    node->value = value;
    node->next = NULL;

    return node;
}

/* Interner Helfer: liefert den Knoten an Position index (index muss gueltig sein). */
static LinkedListNodeLong *LinkedListLong_NodeAt(const LinkedListLong *list, size_t index)
{
    LinkedListNodeLong *current = list->head;

    for (size_t i = 0; i < index; i++)
    {
        current = current->next;
    }

    return current;
}

/* Initialisiert eine leere Liste. */
void LinkedListLong_Init(LinkedListLong *list)
{
    if (list == NULL)
    {
        return;
    }

    list->head = NULL;
    list->tail = NULL;
    list->size = 0;
}

/* Fuegt value vorn ein. */
bool LinkedListLong_PushFront(LinkedListLong *list, long value)
{
    if (list == NULL)
    {
        return false;
    }

    LinkedListNodeLong *node = LinkedListLong_NewNode(value);

    if (node == NULL)
    {
        return false;
    }

    node->next = list->head;
    list->head = node;

    if (list->tail == NULL)
    {
        list->tail = node;
    }

    list->size++;

    return true;
}

/* Fuegt value hinten ein (ueber den tail-Zeiger in O(1)). */
bool LinkedListLong_PushBack(LinkedListLong *list, long value)
{
    if (list == NULL)
    {
        return false;
    }

    LinkedListNodeLong *node = LinkedListLong_NewNode(value);

    if (node == NULL)
    {
        return false;
    }

    if (list->tail == NULL)
    {
        list->head = node;
    }
    else
    {
        list->tail->next = node;
    }

    list->tail = node;
    list->size++;

    return true;
}

/* Fuegt value an Position index ein. */
bool LinkedListLong_Insert(LinkedListLong *list, size_t index, long value)
{
    if (list == NULL || index > list->size)
    {
        return false;
    }

    if (index == 0)
    {
        return LinkedListLong_PushFront(list, value);
    }

    if (index == list->size)
    {
        return LinkedListLong_PushBack(list, value);
    }

    LinkedListNodeLong *node = LinkedListLong_NewNode(value);

    if (node == NULL)
    {
        return false;
    }

    LinkedListNodeLong *previous = LinkedListLong_NodeAt(list, index - 1);

    node->next = previous->next;
    previous->next = node;
    list->size++;

    return true;
}

/* Entfernt das Element an Position index und pflegt head und tail. */
bool LinkedListLong_Remove(LinkedListLong *list, size_t index)
{
    if (list == NULL || index >= list->size)
    {
        return false;
    }

    LinkedListNodeLong *removed;

    if (index == 0)
    {
        removed = list->head;
        list->head = removed->next;

        if (list->head == NULL)
        {
            list->tail = NULL;
        }
    }
    else
    {
        LinkedListNodeLong *previous = LinkedListLong_NodeAt(list, index - 1);

        removed = previous->next;
        previous->next = removed->next;

        if (removed == list->tail)
        {
            list->tail = previous;
        }
    }

    free(removed);
    list->size--;

    return true;
}

/* Liest das Element an Position index. */
bool LinkedListLong_Get(const LinkedListLong *list, size_t index, long *value)
{
    if (list == NULL || value == NULL || index >= list->size)
    {
        return false;
    }

    *value = LinkedListLong_NodeAt(list, index)->value;

    return true;
}

/* Ueberschreibt das Element an Position index. */
bool LinkedListLong_Set(LinkedListLong *list, size_t index, long value)
{
    if (list == NULL || index >= list->size)
    {
        return false;
    }

    LinkedListLong_NodeAt(list, index)->value = value;

    return true;
}

/* Sucht den Wert und gibt seinen Index zurueck, sonst -1. */
ptrdiff_t LinkedListLong_IndexOf(const LinkedListLong *list, long value)
{
    if (list == NULL)
    {
        return -1;
    }

    const LinkedListNodeLong *current = list->head;
    ptrdiff_t index = 0;

    while (current != NULL)
    {
        if (current->value == value)
        {
            return index;
        }

        current = current->next;
        index++;
    }

    return -1;
}

/* true, wenn der Wert vorkommt. */
bool LinkedListLong_Contains(const LinkedListLong *list, long value)
{
    return LinkedListLong_IndexOf(list, value) != -1;
}

/* Gibt die Anzahl der Elemente zurueck. */
size_t LinkedListLong_GetCount(const LinkedListLong *list)
{
    return list == NULL ? 0 : list->size;
}

/* Gibt alle Knoten frei. */
void LinkedListLong_Clear(LinkedListLong *list)
{
    if (list == NULL)
    {
        return;
    }

    LinkedListNodeLong *current = list->head;

    while (current != NULL)
    {
        LinkedListNodeLong *next = current->next;

        free(current);

        current = next;
    }

    list->head = NULL;
    list->tail = NULL;
    list->size = 0;
}

/* Gibt alle Knoten frei (wie Clear). */
void LinkedListLong_Free(LinkedListLong *list)
{
    LinkedListLong_Clear(list);
}

/* =========================================================
   STACK
   ========================================================= */

/* Initialisiert den Stack; bei Fehler bleibt er in einem gueltigen, leeren Zustand. */
bool StackLong_Init(StackLong *stack, size_t capacity, DsGrowth growth)
{
    if (stack == NULL)
    {
        return false;
    }

    stack->data = NULL;
    stack->count = 0;
    stack->capacity = 0;
    stack->growth = DS_GROWTH_DOUBLE;

    if (!ds_growth_valid(growth))
    {
        return false;
    }

    bool ok;
    stack->data = ds_alloc(capacity, sizeof(long), &ok);

    if (!ok)
    {
        return false;
    }

    stack->capacity = capacity;
    stack->growth = growth;

    return true;
}

/* Legt value oben auf den Stack und waechst bei Bedarf. */
bool StackLong_Push(StackLong *stack, long value)
{
    if (stack == NULL)
    {
        return false;
    }

    if (stack->count == stack->capacity)
    {
        void *temp = ds_grow(stack->data, &stack->capacity, stack->growth, sizeof(long));

        if (temp == NULL)
        {
            return false;
        }

        stack->data = temp;
    }

    stack->data[stack->count] = value;
    stack->count++;

    return true;
}

/* Nimmt das oberste Element herunter. */
bool StackLong_Pop(StackLong *stack, long *value)
{
    if (stack == NULL || value == NULL || stack->count == 0)
    {
        return false;
    }

    stack->count--;
    *value = stack->data[stack->count];

    return true;
}

/* Liest das oberste Element ohne Entfernen. */
bool StackLong_Peek(const StackLong *stack, long *value)
{
    if (stack == NULL || value == NULL || stack->count == 0)
    {
        return false;
    }

    *value = stack->data[stack->count - 1];

    return true;
}

/* true, wenn der Stack leer ist (auch bei NULL). */
bool StackLong_IsEmpty(const StackLong *stack)
{
    return stack == NULL || stack->count == 0;
}

/* Gibt die Anzahl der Elemente zurueck. */
size_t StackLong_GetCount(const StackLong *stack)
{
    return stack == NULL ? 0 : stack->count;
}

/* Leert den Stack, der Speicher bleibt erhalten. */
void StackLong_Clear(StackLong *stack)
{
    if (stack != NULL)
    {
        stack->count = 0;
    }
}

/* Gibt den Speicher frei. */
void StackLong_Free(StackLong *stack)
{
    if (stack == NULL)
    {
        return;
    }

    free(stack->data);

    stack->data = NULL;
    stack->count = 0;
    stack->capacity = 0;
}

/* =========================================================
   QUEUE
   ========================================================= */

/* Initialisiert die Queue; bei Fehler bleibt sie in einem gueltigen, leeren Zustand. */
bool QueueLong_Init(QueueLong *queue, size_t capacity, DsGrowth growth)
{
    if (queue == NULL)
    {
        return false;
    }

    queue->data = NULL;
    queue->front = 0;
    queue->rear = 0;
    queue->count = 0;
    queue->capacity = 0;
    queue->growth = DS_GROWTH_DOUBLE;

    if (!ds_growth_valid(growth))
    {
        return false;
    }

    bool ok;
    queue->data = ds_alloc(capacity, sizeof(long), &ok);

    if (!ok)
    {
        return false;
    }

    queue->capacity = capacity;
    queue->growth = growth;

    return true;
}

/* Interner Helfer: vergroessert den Ringpuffer, wenn er voll ist, und ordnet die Elemente neu. */
static bool QueueLong_EnsureSpace(QueueLong *queue)
{
    if (queue->count < queue->capacity)
    {
        return true;
    }

    size_t newCapacity;

    if (!ds_next_capacity(queue->capacity, queue->growth, sizeof(long), &newCapacity))
    {
        return false;
    }

    long *newData = malloc(newCapacity * sizeof(long));

    if (newData == NULL)
    {
        return false;
    }

    for (size_t i = 0; i < queue->count; i++)
    {
        newData[i] = queue->data[(queue->front + i) % queue->capacity];
    }

    free(queue->data);

    queue->data = newData;
    queue->capacity = newCapacity;
    queue->front = 0;
    queue->rear = queue->count;

    return true;
}

/* Haengt value hinten an. */
bool QueueLong_Enqueue(QueueLong *queue, long value)
{
    if (queue == NULL || !QueueLong_EnsureSpace(queue))
    {
        return false;
    }

    queue->data[queue->rear] = value;
    queue->rear = (queue->rear + 1) % queue->capacity;
    queue->count++;

    return true;
}

/* Entfernt das vorderste Element. */
bool QueueLong_Dequeue(QueueLong *queue, long *value)
{
    if (queue == NULL || value == NULL || queue->count == 0)
    {
        return false;
    }

    *value = queue->data[queue->front];
    queue->front = (queue->front + 1) % queue->capacity;
    queue->count--;

    return true;
}

/* Liest das vorderste Element ohne Entfernen. */
bool QueueLong_Peek(const QueueLong *queue, long *value)
{
    if (queue == NULL || value == NULL || queue->count == 0)
    {
        return false;
    }

    *value = queue->data[queue->front];

    return true;
}

/* true, wenn die Queue leer ist (auch bei NULL). */
bool QueueLong_IsEmpty(const QueueLong *queue)
{
    return queue == NULL || queue->count == 0;
}

/* Gibt die Anzahl der Elemente zurueck. */
size_t QueueLong_GetCount(const QueueLong *queue)
{
    return queue == NULL ? 0 : queue->count;
}

/* Leert die Queue, der Speicher bleibt erhalten. */
void QueueLong_Clear(QueueLong *queue)
{
    if (queue == NULL)
    {
        return;
    }

    queue->front = 0;
    queue->rear = 0;
    queue->count = 0;
}

/* Gibt den Speicher frei. */
void QueueLong_Free(QueueLong *queue)
{
    if (queue == NULL)
    {
        return;
    }

    free(queue->data);

    queue->data = NULL;
    queue->front = 0;
    queue->rear = 0;
    queue->count = 0;
    queue->capacity = 0;
}

/* =========================================================
   HASH TABLE
   ========================================================= */

/* Interner Helfer: mischt die Bits des Schluessels und berechnet den Startindex. */
static size_t HashTableLong_StartIndex(long key, size_t capacity)
{
    uint64_t hash = (uint64_t)key;

    hash ^= hash >> 33;
    hash *= 0xff51afd7ed558ccdULL;
    hash ^= hash >> 33;
    hash *= 0xc4ceb9fe1a85ec53ULL;
    hash ^= hash >> 33;

    return (size_t)(hash % capacity);
}

/* Interner Helfer: sucht key. Liefert true und den Slot, wenn gefunden; sonst false und
   den ersten freien Slot (SIZE_MAX, falls die Tabelle komplett voll ist). */
static bool HashTableLong_FindSlot(const HashTableLong *table, long key, size_t *slot)
{
    size_t index = HashTableLong_StartIndex(key, table->capacity);

    for (size_t i = 0; i < table->capacity; i++)
    {
        if (!table->used[index])
        {
            *slot = index;
            return false;
        }

        if (table->keys[index] == key)
        {
            *slot = index;
            return true;
        }

        index = (index + 1) % table->capacity;
    }

    *slot = SIZE_MAX;

    return false;
}

/* Interner Helfer: legt neue Arrays an und sortiert alle Eintraege neu ein. */
static bool HashTableLong_Resize(HashTableLong *table, size_t newCapacity)
{
    if (newCapacity > SIZE_MAX / sizeof(long))
    {
        return false;
    }

    HashTableLong bigger;

    bigger.keys = malloc(newCapacity * sizeof(long));
    bigger.values = malloc(newCapacity * sizeof(long));
    bigger.used = calloc(newCapacity, sizeof(bool));
    bigger.capacity = newCapacity;
    bigger.count = 0;

    if (bigger.keys == NULL || bigger.values == NULL || bigger.used == NULL)
    {
        free(bigger.keys);
        free(bigger.values);
        free(bigger.used);

        return false;
    }

    for (size_t i = 0; i < table->capacity; i++)
    {
        if (table->used[i])
        {
            size_t slot;

            HashTableLong_FindSlot(&bigger, table->keys[i], &slot);

            bigger.keys[slot] = table->keys[i];
            bigger.values[slot] = table->values[i];
            bigger.used[slot] = true;
            bigger.count++;
        }
    }

    free(table->keys);
    free(table->values);
    free(table->used);

    *table = bigger;

    return true;
}

/* Initialisiert die Tabelle (mindestens 8 Plaetze). */
bool HashTableLong_Init(HashTableLong *table, size_t capacity)
{
    if (table == NULL)
    {
        return false;
    }

    table->keys = NULL;
    table->values = NULL;
    table->used = NULL;
    table->capacity = 0;
    table->count = 0;

    if (capacity < HASHTABLE_MIN_CAPACITY)
    {
        capacity = HASHTABLE_MIN_CAPACITY;
    }

    if (capacity > SIZE_MAX / sizeof(long))
    {
        return false;
    }

    table->keys = malloc(capacity * sizeof(long));
    table->values = malloc(capacity * sizeof(long));
    table->used = calloc(capacity, sizeof(bool));

    if (table->keys == NULL || table->values == NULL || table->used == NULL)
    {
        free(table->keys);
        free(table->values);
        free(table->used);

        table->keys = NULL;
        table->values = NULL;
        table->used = NULL;

        return false;
    }

    table->capacity = capacity;

    return true;
}

/* Fuegt key/value ein, ueberschreibt vorhandene Schluessel und vergroessert bei 75 % Fuellung. */
bool HashTableLong_Insert(HashTableLong *table, long key, long value)
{
    if (table == NULL || table->capacity == 0)
    {
        return false;
    }

    size_t slot;

    if (HashTableLong_FindSlot(table, key, &slot))
    {
        table->values[slot] = value;
        return true;
    }

    if (table->count + 1 > table->capacity - table->capacity / 4)
    {
        if (table->capacity > SIZE_MAX / 2 ||
            !HashTableLong_Resize(table, table->capacity * 2))
        {
            return false;
        }

        HashTableLong_FindSlot(table, key, &slot);
    }

    if (slot == SIZE_MAX)
    {
        return false;
    }

    table->keys[slot] = key;
    table->values[slot] = value;
    table->used[slot] = true;
    table->count++;

    return true;
}

/* Liest den Wert zu key. */
bool HashTableLong_Get(const HashTableLong *table, long key, long *value)
{
    if (table == NULL || value == NULL || table->capacity == 0)
    {
        return false;
    }

    size_t slot;

    if (!HashTableLong_FindSlot(table, key, &slot))
    {
        return false;
    }

    *value = table->values[slot];

    return true;
}

/* true, wenn key vorhanden ist. */
bool HashTableLong_Contains(const HashTableLong *table, long key)
{
    long value;

    return HashTableLong_Get(table, key, &value);
}

/* Entfernt key und rueckt nachfolgende Eintraege nach, damit keine Suchkette reisst. */
bool HashTableLong_Remove(HashTableLong *table, long key)
{
    if (table == NULL || table->capacity == 0)
    {
        return false;
    }

    size_t hole;

    if (!HashTableLong_FindSlot(table, key, &hole))
    {
        return false;
    }

    table->used[hole] = false;
    table->count--;

    size_t next = hole;

    while (true)
    {
        next = (next + 1) % table->capacity;

        if (!table->used[next])
        {
            break;
        }

        size_t ideal = HashTableLong_StartIndex(table->keys[next], table->capacity);

        /* Der Eintrag darf in die Luecke, wenn sein Wunschplatz nicht zwischen hole und next liegt. */
        bool ideal_in_range = (hole <= next)
            ? (ideal > hole && ideal <= next)
            : (ideal > hole || ideal <= next);

        if (!ideal_in_range)
        {
            table->keys[hole] = table->keys[next];
            table->values[hole] = table->values[next];
            table->used[hole] = true;
            table->used[next] = false;

            hole = next;
        }
    }

    return true;
}

/* Gibt die Anzahl der Eintraege zurueck. */
size_t HashTableLong_GetCount(const HashTableLong *table)
{
    return table == NULL ? 0 : table->count;
}

/* Entfernt alle Eintraege, der Speicher bleibt erhalten. */
void HashTableLong_Clear(HashTableLong *table)
{
    if (table == NULL || table->used == NULL)
    {
        return;
    }

    memset(table->used, 0, table->capacity * sizeof(bool));

    table->count = 0;
}

/* Gibt den Speicher frei. */
void HashTableLong_Free(HashTableLong *table)
{
    if (table == NULL)
    {
        return;
    }

    free(table->keys);
    free(table->values);
    free(table->used);

    table->keys = NULL;
    table->values = NULL;
    table->used = NULL;
    table->capacity = 0;
    table->count = 0;
}

/* =========================================================
   HEAP
   ========================================================= */

/* Interner Helfer: true, wenn a im aktuellen Modus vor b stehen muss. */
static bool HeapLong_HasHigherPriority(const HeapLong *heap, long a, long b)
{
    return heap->mode == HEAP_MIN ? a < b : a > b;
}

/* Initialisiert den Heap; bei Fehler bleibt er in einem gueltigen, leeren Zustand. */
bool HeapLong_Init(HeapLong *heap, size_t capacity, HeapMode mode, DsGrowth growth)
{
    if (heap == NULL)
    {
        return false;
    }

    heap->data = NULL;
    heap->size = 0;
    heap->capacity = 0;
    heap->mode = HEAP_MAX;
    heap->growth = DS_GROWTH_DOUBLE;

    if (!ds_growth_valid(growth) || (mode != HEAP_MIN && mode != HEAP_MAX))
    {
        return false;
    }

    bool ok;
    heap->data = ds_alloc(capacity, sizeof(long), &ok);

    if (!ok)
    {
        return false;
    }

    heap->capacity = capacity;
    heap->mode = mode;
    heap->growth = growth;

    return true;
}

/* Fuegt value ein und schiebt es nach oben, bis die Heap-Eigenschaft gilt. */
bool HeapLong_Push(HeapLong *heap, long value)
{
    if (heap == NULL)
    {
        return false;
    }

    if (heap->size == heap->capacity)
    {
        void *temp = ds_grow(heap->data, &heap->capacity, heap->growth, sizeof(long));

        if (temp == NULL)
        {
            return false;
        }

        heap->data = temp;
    }

    size_t index = heap->size;

    heap->data[index] = value;
    heap->size++;

    while (index > 0)
    {
        size_t parent = (index - 1) / 2;

        if (!HeapLong_HasHigherPriority(heap, heap->data[index], heap->data[parent]))
        {
            break;
        }

        long temp = heap->data[index];
        heap->data[index] = heap->data[parent];
        heap->data[parent] = temp;

        index = parent;
    }

    return true;
}

/* Entfernt das oberste Element und laesst das letzte nach unten sinken. */
bool HeapLong_Pop(HeapLong *heap, long *value)
{
    if (heap == NULL || value == NULL || heap->size == 0)
    {
        return false;
    }

    *value = heap->data[0];

    heap->size--;

    if (heap->size == 0)
    {
        return true;
    }

    heap->data[0] = heap->data[heap->size];

    size_t index = 0;

    while (true)
    {
        size_t left = index * 2 + 1;
        size_t right = left + 1;
        size_t best = index;

        if (left < heap->size &&
            HeapLong_HasHigherPriority(heap, heap->data[left], heap->data[best]))
        {
            best = left;
        }

        if (right < heap->size &&
            HeapLong_HasHigherPriority(heap, heap->data[right], heap->data[best]))
        {
            best = right;
        }

        if (best == index)
        {
            break;
        }

        long temp = heap->data[index];
        heap->data[index] = heap->data[best];
        heap->data[best] = temp;

        index = best;
    }

    return true;
}

/* Liest das oberste Element ohne Entfernen. */
bool HeapLong_Peek(const HeapLong *heap, long *value)
{
    if (heap == NULL || value == NULL || heap->size == 0)
    {
        return false;
    }

    *value = heap->data[0];

    return true;
}

/* true, wenn der Heap leer ist (auch bei NULL). */
bool HeapLong_IsEmpty(const HeapLong *heap)
{
    return heap == NULL || heap->size == 0;
}

/* Gibt die Anzahl der Elemente zurueck. */
size_t HeapLong_GetCount(const HeapLong *heap)
{
    return heap == NULL ? 0 : heap->size;
}

/* Leert den Heap, der Speicher bleibt erhalten. */
void HeapLong_Clear(HeapLong *heap)
{
    if (heap != NULL)
    {
        heap->size = 0;
    }
}

/* Gibt den Speicher frei. */
void HeapLong_Free(HeapLong *heap)
{
    if (heap == NULL)
    {
        return;
    }

    free(heap->data);

    heap->data = NULL;
    heap->size = 0;
    heap->capacity = 0;
}

/* =========================================================
   PRIORITY QUEUE
   ========================================================= */

/* Interner Helfer: true, wenn a vor b herauskommen muss (Prioritaet, bei Gleichstand der aeltere). */
static bool PriorityQueueLong_Before(const PriorityQueueLong *queue,
                                 const PriorityQueueNodeLong *a,
                                 const PriorityQueueNodeLong *b)
{
    if (a->priority != b->priority)
    {
        return queue->mode == HEAP_MIN ? a->priority < b->priority
                                       : a->priority > b->priority;
    }

    return a->order < b->order;
}

/* Interner Helfer: vertauscht zwei Knoten. */
static void PriorityQueueLong_Swap(PriorityQueueNodeLong *a, PriorityQueueNodeLong *b)
{
    PriorityQueueNodeLong temp = *a;
    *a = *b;
    *b = temp;
}

/* Initialisiert die Queue; bei Fehler bleibt sie in einem gueltigen, leeren Zustand. */
bool PriorityQueueLong_Init(PriorityQueueLong *queue, size_t capacity, HeapMode mode, DsGrowth growth)
{
    if (queue == NULL)
    {
        return false;
    }

    queue->data = NULL;
    queue->size = 0;
    queue->capacity = 0;
    queue->nextOrder = 0;
    queue->mode = HEAP_MAX;
    queue->growth = DS_GROWTH_DOUBLE;

    if (!ds_growth_valid(growth) || (mode != HEAP_MIN && mode != HEAP_MAX))
    {
        return false;
    }

    bool ok;
    queue->data = ds_alloc(capacity, sizeof(PriorityQueueNodeLong), &ok);

    if (!ok)
    {
        return false;
    }

    queue->capacity = capacity;
    queue->mode = mode;
    queue->growth = growth;

    return true;
}

/* Fuegt value mit priority ein und sortiert es per Heap-Schritt nach oben. */
bool PriorityQueueLong_Enqueue(PriorityQueueLong *queue, long value, long priority)
{
    if (queue == NULL)
    {
        return false;
    }

    if (queue->size == queue->capacity)
    {
        void *temp = ds_grow(queue->data, &queue->capacity, queue->growth,
                             sizeof(PriorityQueueNodeLong));

        if (temp == NULL)
        {
            return false;
        }

        queue->data = temp;
    }

    size_t index = queue->size;

    queue->data[index].value = value;
    queue->data[index].priority = priority;
    queue->data[index].order = queue->nextOrder++;
    queue->size++;

    while (index > 0)
    {
        size_t parent = (index - 1) / 2;

        if (!PriorityQueueLong_Before(queue, &queue->data[index], &queue->data[parent]))
        {
            break;
        }

        PriorityQueueLong_Swap(&queue->data[index], &queue->data[parent]);

        index = parent;
    }

    return true;
}

/* Entfernt das wichtigste Element und laesst das letzte nach unten sinken. */
bool PriorityQueueLong_Dequeue(PriorityQueueLong *queue, long *value, long *priority)
{
    if (queue == NULL || value == NULL || queue->size == 0)
    {
        return false;
    }

    *value = queue->data[0].value;

    if (priority != NULL)
    {
        *priority = queue->data[0].priority;
    }

    queue->size--;

    if (queue->size == 0)
    {
        return true;
    }

    queue->data[0] = queue->data[queue->size];

    size_t index = 0;

    while (true)
    {
        size_t left = index * 2 + 1;
        size_t right = left + 1;
        size_t best = index;

        if (left < queue->size &&
            PriorityQueueLong_Before(queue, &queue->data[left], &queue->data[best]))
        {
            best = left;
        }

        if (right < queue->size &&
            PriorityQueueLong_Before(queue, &queue->data[right], &queue->data[best]))
        {
            best = right;
        }

        if (best == index)
        {
            break;
        }

        PriorityQueueLong_Swap(&queue->data[index], &queue->data[best]);

        index = best;
    }

    return true;
}

/* Liest das wichtigste Element ohne Entfernen. */
bool PriorityQueueLong_Peek(const PriorityQueueLong *queue, long *value, long *priority)
{
    if (queue == NULL || value == NULL || queue->size == 0)
    {
        return false;
    }

    *value = queue->data[0].value;

    if (priority != NULL)
    {
        *priority = queue->data[0].priority;
    }

    return true;
}

/* true, wenn die Queue leer ist (auch bei NULL). */
bool PriorityQueueLong_IsEmpty(const PriorityQueueLong *queue)
{
    return queue == NULL || queue->size == 0;
}

/* Gibt die Anzahl der Elemente zurueck. */
size_t PriorityQueueLong_GetCount(const PriorityQueueLong *queue)
{
    return queue == NULL ? 0 : queue->size;
}

/* Leert die Queue, der Speicher bleibt erhalten. */
void PriorityQueueLong_Clear(PriorityQueueLong *queue)
{
    if (queue == NULL)
    {
        return;
    }

    queue->size = 0;
    queue->nextOrder = 0;
}

/* Gibt den Speicher frei. */
void PriorityQueueLong_Free(PriorityQueueLong *queue)
{
    if (queue == NULL)
    {
        return;
    }

    free(queue->data);

    queue->data = NULL;
    queue->size = 0;
    queue->capacity = 0;
    queue->nextOrder = 0;
}

/* =========================================================
   HASH SET
   ========================================================= */

/* Initialisiert die Menge. */
bool HashSetLong_Init(HashSetLong *set, size_t capacity)
{
    if (set == NULL)
    {
        return false;
    }

    return HashTableLong_Init(&set->table, capacity);
}

/* Fuegt value ein; false, wenn es schon enthalten ist oder bei Fehler. */
bool HashSetLong_Insert(HashSetLong *set, long value)
{
    if (set == NULL || HashTableLong_Contains(&set->table, value))
    {
        return false;
    }

    return HashTableLong_Insert(&set->table, value, 1);
}

/* true, wenn value enthalten ist. */
bool HashSetLong_Contains(const HashSetLong *set, long value)
{
    return set != NULL && HashTableLong_Contains(&set->table, value);
}

/* Entfernt value. */
bool HashSetLong_Remove(HashSetLong *set, long value)
{
    return set != NULL && HashTableLong_Remove(&set->table, value);
}

/* Gibt die Anzahl der Elemente zurueck. */
size_t HashSetLong_GetCount(const HashSetLong *set)
{
    return set == NULL ? 0 : HashTableLong_GetCount(&set->table);
}

/* Entfernt alle Elemente. */
void HashSetLong_Clear(HashSetLong *set)
{
    if (set != NULL)
    {
        HashTableLong_Clear(&set->table);
    }
}

/* Gibt den Speicher frei. */
void HashSetLong_Free(HashSetLong *set)
{
    if (set != NULL)
    {
        HashTableLong_Free(&set->table);
    }
}

/* =========================================================
   DOUBLY LINKED LIST
   ========================================================= */

/* Interner Helfer: liefert den Knoten an Position index und startet vom naeheren Ende. */
static DoublyLinkedListNodeLong *DoublyLinkedListLong_NodeAt(const DoublyLinkedListLong *list, size_t index)
{
    DoublyLinkedListNodeLong *current;

    if (index < list->size / 2)
    {
        current = list->head;

        for (size_t i = 0; i < index; i++)
        {
            current = current->next;
        }
    }
    else
    {
        current = list->tail;

        for (size_t i = list->size - 1; i > index; i--)
        {
            current = current->prev;
        }
    }

    return current;
}

/* Initialisiert eine leere Liste. */
void DoublyLinkedListLong_Init(DoublyLinkedListLong *list)
{
    if (list == NULL)
    {
        return;
    }

    list->head = NULL;
    list->tail = NULL;
    list->size = 0;
}

/* Fuegt value vorn ein. */
bool DoublyLinkedListLong_PushFront(DoublyLinkedListLong *list, long value)
{
    if (list == NULL)
    {
        return false;
    }

    DoublyLinkedListNodeLong *node = malloc(sizeof(DoublyLinkedListNodeLong));

    if (node == NULL)
    {
        return false;
    }

    node->value = value;
    node->prev = NULL;
    node->next = list->head;

    if (list->head != NULL)
    {
        list->head->prev = node;
    }
    else
    {
        list->tail = node;
    }

    list->head = node;
    list->size++;

    return true;
}

/* Fuegt value hinten ein. */
bool DoublyLinkedListLong_PushBack(DoublyLinkedListLong *list, long value)
{
    if (list == NULL)
    {
        return false;
    }

    DoublyLinkedListNodeLong *node = malloc(sizeof(DoublyLinkedListNodeLong));

    if (node == NULL)
    {
        return false;
    }

    node->value = value;
    node->prev = list->tail;
    node->next = NULL;

    if (list->tail != NULL)
    {
        list->tail->next = node;
    }
    else
    {
        list->head = node;
    }

    list->tail = node;
    list->size++;

    return true;
}

/* Fuegt value an Position index ein. */
bool DoublyLinkedListLong_Insert(DoublyLinkedListLong *list, size_t index, long value)
{
    if (list == NULL || index > list->size)
    {
        return false;
    }

    if (index == 0)
    {
        return DoublyLinkedListLong_PushFront(list, value);
    }

    if (index == list->size)
    {
        return DoublyLinkedListLong_PushBack(list, value);
    }

    DoublyLinkedListNodeLong *node = malloc(sizeof(DoublyLinkedListNodeLong));

    if (node == NULL)
    {
        return false;
    }

    DoublyLinkedListNodeLong *current = DoublyLinkedListLong_NodeAt(list, index);

    node->value = value;
    node->prev = current->prev;
    node->next = current;

    current->prev->next = node;
    current->prev = node;

    list->size++;

    return true;
}

/* Entfernt das Element an Position index. */
bool DoublyLinkedListLong_Remove(DoublyLinkedListLong *list, size_t index)
{
    if (list == NULL || index >= list->size)
    {
        return false;
    }

    DoublyLinkedListNodeLong *current = DoublyLinkedListLong_NodeAt(list, index);

    if (current->prev != NULL)
    {
        current->prev->next = current->next;
    }
    else
    {
        list->head = current->next;
    }

    if (current->next != NULL)
    {
        current->next->prev = current->prev;
    }
    else
    {
        list->tail = current->prev;
    }

    free(current);
    list->size--;

    return true;
}

/* Ueberschreibt das Element an Position index. */
bool DoublyLinkedListLong_Set(DoublyLinkedListLong *list, size_t index, long value)
{
    if (list == NULL || index >= list->size)
    {
        return false;
    }

    DoublyLinkedListLong_NodeAt(list, index)->value = value;

    return true;
}

/* Liest das Element an Position index. */
bool DoublyLinkedListLong_Get(const DoublyLinkedListLong *list, size_t index, long *value)
{
    if (list == NULL || value == NULL || index >= list->size)
    {
        return false;
    }

    *value = DoublyLinkedListLong_NodeAt(list, index)->value;

    return true;
}

/* Sucht den Wert und gibt seinen Index zurueck, sonst -1. */
ptrdiff_t DoublyLinkedListLong_IndexOf(const DoublyLinkedListLong *list, long value)
{
    if (list == NULL)
    {
        return -1;
    }

    const DoublyLinkedListNodeLong *current = list->head;
    ptrdiff_t index = 0;

    while (current != NULL)
    {
        if (current->value == value)
        {
            return index;
        }

        current = current->next;
        index++;
    }

    return -1;
}

/* true, wenn der Wert vorkommt. */
bool DoublyLinkedListLong_Contains(const DoublyLinkedListLong *list, long value)
{
    return DoublyLinkedListLong_IndexOf(list, value) != -1;
}

/* Gibt die Anzahl der Elemente zurueck. */
size_t DoublyLinkedListLong_GetCount(const DoublyLinkedListLong *list)
{
    return list == NULL ? 0 : list->size;
}

/* Gibt alle Knoten frei. */
void DoublyLinkedListLong_Clear(DoublyLinkedListLong *list)
{
    if (list == NULL)
    {
        return;
    }

    DoublyLinkedListNodeLong *current = list->head;

    while (current != NULL)
    {
        DoublyLinkedListNodeLong *next = current->next;

        free(current);

        current = next;
    }

    list->head = NULL;
    list->tail = NULL;
    list->size = 0;
}

/* Gibt alle Knoten frei (wie Clear). */
void DoublyLinkedListLong_Free(DoublyLinkedListLong *list)
{
    DoublyLinkedListLong_Clear(list);
}

/* =========================================================
   RING BUFFER
   ========================================================= */

/* Initialisiert den Puffer; capacity muss > 0 sein. */
bool RingBufferLong_Init(RingBufferLong *buffer, size_t capacity)
{
    if (buffer == NULL)
    {
        return false;
    }

    buffer->data = NULL;
    buffer->head = 0;
    buffer->tail = 0;
    buffer->count = 0;
    buffer->capacity = 0;

    if (capacity == 0)
    {
        return false;
    }

    bool ok;
    buffer->data = ds_alloc(capacity, sizeof(long), &ok);

    if (!ok)
    {
        return false;
    }

    buffer->capacity = capacity;

    return true;
}

/* Schreibt value ans Ende; false, wenn voll. */
bool RingBufferLong_Write(RingBufferLong *buffer, long value)
{
    if (buffer == NULL || buffer->data == NULL || buffer->count == buffer->capacity)
    {
        return false;
    }

    buffer->data[buffer->tail] = value;
    buffer->tail = (buffer->tail + 1) % buffer->capacity;
    buffer->count++;

    return true;
}

/* Liest und entfernt das aelteste Element. */
bool RingBufferLong_Read(RingBufferLong *buffer, long *value)
{
    if (buffer == NULL || buffer->data == NULL || value == NULL || buffer->count == 0)
    {
        return false;
    }

    *value = buffer->data[buffer->head];
    buffer->head = (buffer->head + 1) % buffer->capacity;
    buffer->count--;

    return true;
}

/* Liest das aelteste Element ohne Entfernen. */
bool RingBufferLong_Peek(const RingBufferLong *buffer, long *value)
{
    if (buffer == NULL || buffer->data == NULL || value == NULL || buffer->count == 0)
    {
        return false;
    }

    *value = buffer->data[buffer->head];

    return true;
}

/* true, wenn der Puffer leer ist (auch bei NULL). */
bool RingBufferLong_IsEmpty(const RingBufferLong *buffer)
{
    return buffer == NULL || buffer->count == 0;
}

/* true, wenn der Puffer voll ist. */
bool RingBufferLong_IsFull(const RingBufferLong *buffer)
{
    return buffer != NULL && buffer->count == buffer->capacity;
}

/* Gibt die Anzahl der Elemente zurueck. */
size_t RingBufferLong_GetCount(const RingBufferLong *buffer)
{
    return buffer == NULL ? 0 : buffer->count;
}

/* Gibt die Kapazitaet zurueck. */
size_t RingBufferLong_GetCapacity(const RingBufferLong *buffer)
{
    return buffer == NULL ? 0 : buffer->capacity;
}

/* Leert den Puffer. */
void RingBufferLong_Clear(RingBufferLong *buffer)
{
    if (buffer == NULL)
    {
        return;
    }

    buffer->head = 0;
    buffer->tail = 0;
    buffer->count = 0;
}

/* Gibt den Speicher frei. */
void RingBufferLong_Free(RingBufferLong *buffer)
{
    if (buffer == NULL)
    {
        return;
    }

    free(buffer->data);

    buffer->data = NULL;
    buffer->head = 0;
    buffer->tail = 0;
    buffer->count = 0;
    buffer->capacity = 0;
}

/* =========================================================
   DEQUE
   ========================================================= */

/* Initialisiert die Deque; capacity muss > 0 sein. */
bool DequeLong_Init(DequeLong *deque, size_t capacity)
{
    if (deque == NULL)
    {
        return false;
    }

    deque->data = NULL;
    deque->front = 0;
    deque->rear = 0;
    deque->count = 0;
    deque->capacity = 0;

    if (capacity == 0)
    {
        return false;
    }

    bool ok;
    deque->data = ds_alloc(capacity, sizeof(long), &ok);

    if (!ok)
    {
        return false;
    }

    deque->capacity = capacity;

    return true;
}

/* Fuegt value vorn ein; false, wenn voll. */
bool DequeLong_PushFront(DequeLong *deque, long value)
{
    if (deque == NULL || deque->data == NULL || deque->count == deque->capacity)
    {
        return false;
    }

    deque->front = (deque->front + deque->capacity - 1) % deque->capacity;
    deque->data[deque->front] = value;
    deque->count++;

    return true;
}

/* Fuegt value hinten ein; false, wenn voll. */
bool DequeLong_PushBack(DequeLong *deque, long value)
{
    if (deque == NULL || deque->data == NULL || deque->count == deque->capacity)
    {
        return false;
    }

    deque->data[deque->rear] = value;
    deque->rear = (deque->rear + 1) % deque->capacity;
    deque->count++;

    return true;
}

/* Entfernt das vordere Element. */
bool DequeLong_PopFront(DequeLong *deque, long *value)
{
    if (deque == NULL || deque->data == NULL || value == NULL || deque->count == 0)
    {
        return false;
    }

    *value = deque->data[deque->front];
    deque->front = (deque->front + 1) % deque->capacity;
    deque->count--;

    return true;
}

/* Entfernt das hintere Element. */
bool DequeLong_PopBack(DequeLong *deque, long *value)
{
    if (deque == NULL || deque->data == NULL || value == NULL || deque->count == 0)
    {
        return false;
    }

    deque->rear = (deque->rear + deque->capacity - 1) % deque->capacity;
    *value = deque->data[deque->rear];
    deque->count--;

    return true;
}

/* Liest das vordere Element ohne Entfernen. */
bool DequeLong_PeekFront(const DequeLong *deque, long *value)
{
    if (deque == NULL || deque->data == NULL || value == NULL || deque->count == 0)
    {
        return false;
    }

    *value = deque->data[deque->front];

    return true;
}

/* Liest das hintere Element ohne Entfernen. */
bool DequeLong_PeekBack(const DequeLong *deque, long *value)
{
    if (deque == NULL || deque->data == NULL || value == NULL || deque->count == 0)
    {
        return false;
    }

    *value = deque->data[(deque->rear + deque->capacity - 1) % deque->capacity];

    return true;
}

/* true, wenn die Deque leer ist (auch bei NULL). */
bool DequeLong_IsEmpty(const DequeLong *deque)
{
    return deque == NULL || deque->count == 0;
}

/* true, wenn die Deque voll ist. */
bool DequeLong_IsFull(const DequeLong *deque)
{
    return deque != NULL && deque->count == deque->capacity;
}

/* Gibt die Anzahl der Elemente zurueck. */
size_t DequeLong_GetCount(const DequeLong *deque)
{
    return deque == NULL ? 0 : deque->count;
}

/* Leert die Deque. */
void DequeLong_Clear(DequeLong *deque)
{
    if (deque == NULL)
    {
        return;
    }

    deque->front = 0;
    deque->rear = 0;
    deque->count = 0;
}

/* Gibt den Speicher frei. */
void DequeLong_Free(DequeLong *deque)
{
    if (deque == NULL)
    {
        return;
    }

    free(deque->data);

    deque->data = NULL;
    deque->front = 0;
    deque->rear = 0;
    deque->count = 0;
    deque->capacity = 0;
}

/* =========================================================
   TREE
   ========================================================= */

/* Interner Helfer: erzeugt einen einzelnen Knoten. */
static TreeNodeLong *TreeLong_CreateNode(long value)
{
    TreeNodeLong *node = malloc(sizeof(TreeNodeLong));

    if (node == NULL)
    {
        return NULL;
    }

    node->value = value;
    node->parent = NULL;
    node->children = NULL;
    node->childCount = 0;
    node->childCapacity = 0;

    return node;
}

/* Interner Helfer: true, wenn node zu diesem Baum gehoert (Weg nach oben, O(Tiefe)). */
static bool TreeLong_Belongs(const TreeLong *tree, const TreeNodeLong *node)
{
    if (tree == NULL || tree->root == NULL || node == NULL)
    {
        return false;
    }

    while (node->parent != NULL)
    {
        node = node->parent;
    }

    return node == tree->root;
}

/* Interner Helfer: gibt node samt Unterbaum iterativ frei (ohne Rekursion) und
   liefert die Anzahl der freigegebenen Knoten. node muss bereits abgehaengt sein. */
static size_t TreeLong_FreeSubtree(TreeNodeLong *node)
{
    size_t freed = 0;
    TreeNodeLong *current = node;

    while (current != NULL)
    {
        if (current->childCount > 0)
        {
            current = current->children[current->childCount - 1];
            continue;
        }

        TreeNodeLong *parent = (current == node) ? NULL : current->parent;

        if (parent != NULL)
        {
            parent->childCount--;
        }

        free(current->children);
        free(current);
        freed++;

        current = parent;
    }

    return freed;
}

/* Initialisiert einen leeren Baum. */
void TreeLong_Init(TreeLong *tree)
{
    if (tree == NULL)
    {
        return;
    }

    tree->root = NULL;
    tree->size = 0;
}

/* Fuegt ein Kind unter parent ein (parent == NULL: Wurzel) und gibt den neuen Knoten zurueck. */
TreeNodeLong *TreeLong_AddChild(TreeLong *tree, TreeNodeLong *parent, long value)
{
    if (tree == NULL)
    {
        return NULL;
    }

    if (parent == NULL)
    {
        if (tree->root != NULL)
        {
            return NULL;
        }

        TreeNodeLong *root = TreeLong_CreateNode(value);

        if (root == NULL)
        {
            return NULL;
        }

        tree->root = root;
        tree->size = 1;

        return root;
    }

    if (!TreeLong_Belongs(tree, parent))
    {
        return NULL;
    }

    if (parent->childCount == parent->childCapacity)
    {
        size_t newCapacity = parent->childCapacity == 0 ? 2 : parent->childCapacity * 2;

        if (parent->childCapacity > SIZE_MAX / 2 ||
            newCapacity > SIZE_MAX / sizeof(TreeNodeLong *))
        {
            return NULL;
        }

        TreeNodeLong **temp = realloc(parent->children, newCapacity * sizeof(TreeNodeLong *));

        if (temp == NULL)
        {
            return NULL;
        }

        parent->children = temp;
        parent->childCapacity = newCapacity;
    }

    TreeNodeLong *child = TreeLong_CreateNode(value);

    if (child == NULL)
    {
        return NULL;
    }

    child->parent = parent;
    parent->children[parent->childCount] = child;
    parent->childCount++;
    tree->size++;

    return child;
}

/* Entfernt node samt Unterbaum. */
bool TreeLong_Remove(TreeLong *tree, TreeNodeLong *node)
{
    if (!TreeLong_Belongs(tree, node))
    {
        return false;
    }

    if (node == tree->root)
    {
        TreeLong_Clear(tree);
        return true;
    }

    TreeNodeLong *parent = node->parent;
    size_t index = 0;

    while (index < parent->childCount && parent->children[index] != node)
    {
        index++;
    }

    if (index == parent->childCount)
    {
        return false;
    }

    memmove(&parent->children[index],
            &parent->children[index + 1],
            (parent->childCount - index - 1) * sizeof(TreeNodeLong *));

    parent->childCount--;
    node->parent = NULL;

    tree->size -= TreeLong_FreeSubtree(node);

    return true;
}

/* Sucht den ersten Knoten mit diesem Wert per Tiefensuche (iterativ). NULL, wenn nicht gefunden. */
TreeNodeLong *TreeLong_Find(const TreeLong *tree, long value)
{
    if (tree == NULL || tree->root == NULL)
    {
        return NULL;
    }

    size_t capacity = 16;
    size_t top = 0;
    TreeNodeLong **stack = malloc(capacity * sizeof(TreeNodeLong *));
    TreeNodeLong *found = NULL;

    if (stack == NULL)
    {
        return NULL;
    }

    stack[top++] = tree->root;

    while (top > 0)
    {
        TreeNodeLong *node = stack[--top];

        if (node->value == value)
        {
            found = node;
            break;
        }

        for (size_t i = node->childCount; i > 0; i--)
        {
            if (top == capacity)
            {
                if (capacity > SIZE_MAX / 2 / sizeof(TreeNodeLong *))
                {
                    free(stack);
                    return NULL;
                }

                TreeNodeLong **temp = realloc(stack, capacity * 2 * sizeof(TreeNodeLong *));

                if (temp == NULL)
                {
                    free(stack);
                    return NULL;
                }

                stack = temp;
                capacity *= 2;
            }

            stack[top++] = node->children[i - 1];
        }
    }

    free(stack);

    return found;
}

/* Gibt den Elternknoten zurueck. */
TreeNodeLong *TreeLong_GetParent(const TreeNodeLong *node)
{
    return node == NULL ? NULL : node->parent;
}

/* Gibt das Kind an Position index zurueck. */
TreeNodeLong *TreeLong_GetChild(const TreeNodeLong *node, size_t index)
{
    if (node == NULL || index >= node->childCount)
    {
        return NULL;
    }

    return node->children[index];
}

/* Gibt die Anzahl der direkten Kinder zurueck. */
size_t TreeLong_GetChildCount(const TreeNodeLong *node)
{
    return node == NULL ? 0 : node->childCount;
}

/* Gibt die Gesamtzahl aller Knoten zurueck. */
size_t TreeLong_GetSize(const TreeLong *tree)
{
    return tree == NULL ? 0 : tree->size;
}

/* true, wenn der Baum leer ist (auch bei NULL). */
bool TreeLong_IsEmpty(const TreeLong *tree)
{
    return tree == NULL || tree->root == NULL;
}

/* true, wenn node keinen Elternknoten hat. */
bool TreeLong_IsRoot(const TreeNodeLong *node)
{
    return node != NULL && node->parent == NULL;
}

/* true, wenn node keine Kinder hat. */
bool TreeLong_IsLeaf(const TreeNodeLong *node)
{
    return node != NULL && node->childCount == 0;
}

/* Entfernt alle Knoten. */
void TreeLong_Clear(TreeLong *tree)
{
    if (tree == NULL)
    {
        return;
    }

    if (tree->root != NULL)
    {
        TreeLong_FreeSubtree(tree->root);
    }

    tree->root = NULL;
    tree->size = 0;
}

/* Gibt den ganzen Baum frei (wie Clear). */
void TreeLong_Free(TreeLong *tree)
{
    TreeLong_Clear(tree);
}

/* =========================================================
   FLAT TREE
   ========================================================= */

/* Interner Helfer: prueft, ob index ein gueltiger Knotenindex ist. */
static bool FlatTreeLong_IsValidIndex(const FlatTreeLong *tree, ptrdiff_t index)
{
    return tree != NULL && tree->nodes != NULL &&
           index >= 0 && (size_t)index < tree->size;
}

/* Interner Helfer: haengt den Knoten aus der Kinderliste seines Elternknotens aus. */
static void FlatTreeLong_Unlink(FlatTreeLong *tree, ptrdiff_t index)
{
    FlatTreeNodeLong *node = &tree->nodes[index];
    FlatTreeNodeLong *parent = &tree->nodes[node->parentIndex];
    ptrdiff_t next = node->nextSiblingIndex;

    if (parent->firstChildIndex == index)
    {
        parent->firstChildIndex = next;

        if (parent->lastChildIndex == index)
        {
            parent->lastChildIndex = FLATTREE_NONE;
        }
    }
    else
    {
        ptrdiff_t previous = parent->firstChildIndex;

        while (tree->nodes[previous].nextSiblingIndex != index)
        {
            previous = tree->nodes[previous].nextSiblingIndex;
        }

        tree->nodes[previous].nextSiblingIndex = next;

        if (parent->lastChildIndex == index)
        {
            parent->lastChildIndex = previous;
        }
    }
}

/* Initialisiert einen leeren Baum. */
void FlatTreeLong_Init(FlatTreeLong *tree)
{
    if (tree == NULL)
    {
        return;
    }

    tree->nodes = NULL;
    tree->size = 0;
    tree->capacity = 0;
    tree->rootIndex = FLATTREE_NONE;
}

/* Fuegt einen Knoten ein und gibt seinen Index zurueck (-1 bei Fehler). */
ptrdiff_t FlatTreeLong_AddNode(FlatTreeLong *tree, ptrdiff_t parentIndex, long value)
{
    if (tree == NULL)
    {
        return -1;
    }

    if (parentIndex == FLATTREE_NONE)
    {
        if (tree->rootIndex != FLATTREE_NONE)
        {
            return -1;
        }
    }
    else if (!FlatTreeLong_IsValidIndex(tree, parentIndex))
    {
        return -1;
    }

    if (tree->size == tree->capacity)
    {
        void *temp = ds_grow(tree->nodes, &tree->capacity, DS_GROWTH_DOUBLE, sizeof(FlatTreeNodeLong));

        if (temp == NULL)
        {
            return -1;
        }

        tree->nodes = temp;
    }

    if (tree->size > (size_t)PTRDIFF_MAX)
    {
        return -1;
    }

    ptrdiff_t newIndex = (ptrdiff_t)tree->size;
    FlatTreeNodeLong *node = &tree->nodes[newIndex];

    node->value = value;
    node->parentIndex = parentIndex;
    node->firstChildIndex = FLATTREE_NONE;
    node->lastChildIndex = FLATTREE_NONE;
    node->nextSiblingIndex = FLATTREE_NONE;

    if (parentIndex == FLATTREE_NONE)
    {
        tree->rootIndex = newIndex;
    }
    else
    {
        FlatTreeNodeLong *parent = &tree->nodes[parentIndex];

        if (parent->firstChildIndex == FLATTREE_NONE)
        {
            parent->firstChildIndex = newIndex;
        }
        else
        {
            tree->nodes[parent->lastChildIndex].nextSiblingIndex = newIndex;
        }

        parent->lastChildIndex = newIndex;
    }

    tree->size++;

    return newIndex;
}

/* Entfernt den Knoten samt Unterbaum und komprimiert das Array (Indizes koennen sich aendern).
   Kinder haben immer einen groesseren Index als ihr Elternknoten, das nutzt die Markierung. */
bool FlatTreeLong_Remove(FlatTreeLong *tree, ptrdiff_t index)
{
    if (!FlatTreeLong_IsValidIndex(tree, index))
    {
        return false;
    }

    if (index == tree->rootIndex)
    {
        FlatTreeLong_Clear(tree);
        return true;
    }

    size_t oldSize = tree->size;

    if (oldSize > SIZE_MAX / sizeof(ptrdiff_t))
    {
        return false;
    }

    /* map[i] == -1: Knoten wird entfernt, sonst spaeter der neue Index. */
    ptrdiff_t *map = calloc(oldSize, sizeof(ptrdiff_t));

    if (map == NULL)
    {
        return false;
    }

    FlatTreeLong_Unlink(tree, index);

    map[index] = -1;

    for (size_t i = (size_t)index + 1; i < oldSize; i++)
    {
        ptrdiff_t parent = tree->nodes[i].parentIndex;

        if (parent != FLATTREE_NONE && map[parent] == -1)
        {
            map[i] = -1;
        }
    }

    size_t newSize = 0;

    for (size_t i = 0; i < oldSize; i++)
    {
        if (map[i] != -1)
        {
            map[i] = (ptrdiff_t)newSize;
            newSize++;
        }
    }

    for (size_t i = 0; i < oldSize; i++)
    {
        if (map[i] != -1)
        {
            tree->nodes[map[i]] = tree->nodes[i];
        }
    }

    for (size_t i = 0; i < newSize; i++)
    {
        FlatTreeNodeLong *node = &tree->nodes[i];

        if (node->parentIndex != FLATTREE_NONE)
        {
            node->parentIndex = map[node->parentIndex];
        }

        if (node->firstChildIndex != FLATTREE_NONE)
        {
            node->firstChildIndex = map[node->firstChildIndex];
        }

        if (node->lastChildIndex != FLATTREE_NONE)
        {
            node->lastChildIndex = map[node->lastChildIndex];
        }

        if (node->nextSiblingIndex != FLATTREE_NONE)
        {
            node->nextSiblingIndex = map[node->nextSiblingIndex];
        }
    }

    tree->rootIndex = map[tree->rootIndex];
    tree->size = newSize;

    free(map);

    return true;
}

/* Sucht den ersten Knoten mit diesem Wert. */
ptrdiff_t FlatTreeLong_Find(const FlatTreeLong *tree, long value)
{
    if (tree == NULL || tree->nodes == NULL)
    {
        return -1;
    }

    for (size_t i = 0; i < tree->size; i++)
    {
        if (tree->nodes[i].value == value)
        {
            return (ptrdiff_t)i;
        }
    }

    return -1;
}

/* Gibt den Elternindex zurueck. */
ptrdiff_t FlatTreeLong_GetParent(const FlatTreeLong *tree, ptrdiff_t index)
{
    return FlatTreeLong_IsValidIndex(tree, index) ? tree->nodes[index].parentIndex : -1;
}

/* Gibt den Index des ersten Kindes zurueck. */
ptrdiff_t FlatTreeLong_GetFirstChild(const FlatTreeLong *tree, ptrdiff_t index)
{
    return FlatTreeLong_IsValidIndex(tree, index) ? tree->nodes[index].firstChildIndex : -1;
}

/* Gibt den Index des naechsten Geschwisters zurueck. */
ptrdiff_t FlatTreeLong_GetNextSibling(const FlatTreeLong *tree, ptrdiff_t index)
{
    return FlatTreeLong_IsValidIndex(tree, index) ? tree->nodes[index].nextSiblingIndex : -1;
}

/* Zaehlt die direkten Kinder. */
ptrdiff_t FlatTreeLong_GetChildCount(const FlatTreeLong *tree, ptrdiff_t index)
{
    if (!FlatTreeLong_IsValidIndex(tree, index))
    {
        return -1;
    }

    ptrdiff_t count = 0;
    ptrdiff_t child = tree->nodes[index].firstChildIndex;

    while (child != FLATTREE_NONE)
    {
        count++;
        child = tree->nodes[child].nextSiblingIndex;
    }

    return count;
}

/* Gibt die Anzahl aller Knoten zurueck. */
size_t FlatTreeLong_GetSize(const FlatTreeLong *tree)
{
    return tree == NULL ? 0 : tree->size;
}

/* true, wenn der Baum leer ist (auch bei NULL). */
bool FlatTreeLong_IsEmpty(const FlatTreeLong *tree)
{
    return tree == NULL || tree->size == 0;
}

/* true, wenn index die Wurzel ist. */
bool FlatTreeLong_IsRoot(const FlatTreeLong *tree, ptrdiff_t index)
{
    return FlatTreeLong_IsValidIndex(tree, index) && index == tree->rootIndex;
}

/* true, wenn der Knoten keine Kinder hat. */
bool FlatTreeLong_IsLeaf(const FlatTreeLong *tree, ptrdiff_t index)
{
    return FlatTreeLong_IsValidIndex(tree, index) &&
           tree->nodes[index].firstChildIndex == FLATTREE_NONE;
}

/* Entfernt alle Knoten, der Speicher bleibt erhalten. */
void FlatTreeLong_Clear(FlatTreeLong *tree)
{
    if (tree == NULL)
    {
        return;
    }

    tree->size = 0;
    tree->rootIndex = FLATTREE_NONE;
}

/* Gibt den Speicher frei. */
void FlatTreeLong_Free(FlatTreeLong *tree)
{
    if (tree == NULL)
    {
        return;
    }

    free(tree->nodes);

    tree->nodes = NULL;
    tree->size = 0;
    tree->capacity = 0;
    tree->rootIndex = FLATTREE_NONE;
}

/* =========================================================
   BINARY TREE
   ========================================================= */

/* Interner Helfer: zaehlt die Knoten eines Unterbaums. */
static size_t BinaryTreeLong_CountNodes(const BinaryTreeNodeLong *node)
{
    if (node == NULL)
    {
        return 0;
    }

    return 1 + BinaryTreeLong_CountNodes(node->left) + BinaryTreeLong_CountNodes(node->right);
}

/* Interner Helfer: berechnet die Hoehe eines Unterbaums. */
static size_t BinaryTreeLong_NodeHeight(const BinaryTreeNodeLong *node)
{
    if (node == NULL)
    {
        return 0;
    }

    size_t left = BinaryTreeLong_NodeHeight(node->left);
    size_t right = BinaryTreeLong_NodeHeight(node->right);

    return (left > right ? left : right) + 1;
}

/* Interner Helfer: sucht einen Wert in einem Unterbaum. */
static bool BinaryTreeLong_ContainsValue(const BinaryTreeNodeLong *node, long value)
{
    if (node == NULL)
    {
        return false;
    }

    return node->value == value ||
           BinaryTreeLong_ContainsValue(node->left, value) ||
           BinaryTreeLong_ContainsValue(node->right, value);
}

/* Interner Helfer: true, wenn node zu diesem Baum gehoert (Weg nach oben, O(Tiefe)). */
static bool BinaryTreeLong_Belongs(const BinaryTreeLong *tree, const BinaryTreeNodeLong *node)
{
    if (tree == NULL || tree->root == NULL || node == NULL)
    {
        return false;
    }

    while (node->parent != NULL)
    {
        node = node->parent;
    }

    return node == tree->root;
}

/* Interner Helfer: besucht Wurzel, links, rechts. */
static void BinaryTreeLong_WalkPreorder(const BinaryTreeNodeLong *node,
                                    BinaryTreeVisitFnLong visit,
                                    void *context)
{
    if (node == NULL)
    {
        return;
    }

    visit(node->value, context);
    BinaryTreeLong_WalkPreorder(node->left, visit, context);
    BinaryTreeLong_WalkPreorder(node->right, visit, context);
}

/* Interner Helfer: besucht links, Wurzel, rechts. */
static void BinaryTreeLong_WalkInorder(const BinaryTreeNodeLong *node,
                                   BinaryTreeVisitFnLong visit,
                                   void *context)
{
    if (node == NULL)
    {
        return;
    }

    BinaryTreeLong_WalkInorder(node->left, visit, context);
    visit(node->value, context);
    BinaryTreeLong_WalkInorder(node->right, visit, context);
}

/* Interner Helfer: besucht links, rechts, Wurzel. */
static void BinaryTreeLong_WalkPostorder(const BinaryTreeNodeLong *node,
                                     BinaryTreeVisitFnLong visit,
                                     void *context)
{
    if (node == NULL)
    {
        return;
    }

    BinaryTreeLong_WalkPostorder(node->left, visit, context);
    BinaryTreeLong_WalkPostorder(node->right, visit, context);
    visit(node->value, context);
}

/* Initialisiert einen leeren Baum. */
bool BinaryTreeLong_Init(BinaryTreeLong *tree)
{
    if (tree == NULL)
    {
        return false;
    }

    tree->root = NULL;
    tree->size = 0;

    return true;
}

/* Erzeugt einen einzelnen, unverbundenen Knoten. */
BinaryTreeNodeLong *BinaryTreeLong_CreateNode(long value)
{
    BinaryTreeNodeLong *node = malloc(sizeof(BinaryTreeNodeLong));

    if (node == NULL)
    {
        return NULL;
    }

    node->value = value;
    node->parent = NULL;
    node->left = NULL;
    node->right = NULL;

    return node;
}

/* Setzt node als Wurzel des leeren Baums. */
bool BinaryTreeLong_SetRoot(BinaryTreeLong *tree, BinaryTreeNodeLong *node)
{
    if (tree == NULL || node == NULL || tree->root != NULL || node->parent != NULL)
    {
        return false;
    }

    tree->root = node;
    tree->size = BinaryTreeLong_CountNodes(node);

    return true;
}

/* Interner Helfer: gemeinsame Pruefungen fuer SetLeft und SetRight. */
static bool BinaryTreeLong_CanAttach(const BinaryTreeLong *tree,
                                 const BinaryTreeNodeLong *parent,
                                 const BinaryTreeNodeLong *child,
                                 size_t *count)
{
    if (tree == NULL || parent == NULL || child == NULL)
    {
        return false;
    }

    /* child muss frei sein und darf nicht schon die Wurzel sein (das waere ein Zyklus). */
    if (child->parent != NULL || child == tree->root)
    {
        return false;
    }

    if (!BinaryTreeLong_Belongs(tree, parent))
    {
        return false;
    }

    *count = BinaryTreeLong_CountNodes(child);

    return *count <= SIZE_MAX - tree->size;
}

/* Haengt child als linkes Kind an parent. */
bool BinaryTreeLong_SetLeft(BinaryTreeLong *tree, BinaryTreeNodeLong *parent, BinaryTreeNodeLong *child)
{
    size_t count;

    if (!BinaryTreeLong_CanAttach(tree, parent, child, &count) || parent->left != NULL)
    {
        return false;
    }

    parent->left = child;
    child->parent = parent;
    tree->size += count;

    return true;
}

/* Haengt child als rechtes Kind an parent. */
bool BinaryTreeLong_SetRight(BinaryTreeLong *tree, BinaryTreeNodeLong *parent, BinaryTreeNodeLong *child)
{
    size_t count;

    if (!BinaryTreeLong_CanAttach(tree, parent, child, &count) || parent->right != NULL)
    {
        return false;
    }

    parent->right = child;
    child->parent = parent;
    tree->size += count;

    return true;
}

/* Gibt das linke Kind zurueck. */
BinaryTreeNodeLong *BinaryTreeLong_GetLeft(const BinaryTreeNodeLong *node)
{
    return node == NULL ? NULL : node->left;
}

/* Gibt das rechte Kind zurueck. */
BinaryTreeNodeLong *BinaryTreeLong_GetRight(const BinaryTreeNodeLong *node)
{
    return node == NULL ? NULL : node->right;
}

/* true, wenn der Wert irgendwo im Baum vorkommt. */
bool BinaryTreeLong_Contains(const BinaryTreeLong *tree, long value)
{
    return tree != NULL && BinaryTreeLong_ContainsValue(tree->root, value);
}

/* Gibt die Anzahl aller Knoten zurueck. */
size_t BinaryTreeLong_Count(const BinaryTreeLong *tree)
{
    return tree == NULL ? 0 : tree->size;
}

/* Gibt die Hoehe des Baums zurueck. */
size_t BinaryTreeLong_Height(const BinaryTreeLong *tree)
{
    return tree == NULL ? 0 : BinaryTreeLong_NodeHeight(tree->root);
}

/* true, wenn der Baum leer ist (auch bei NULL). */
bool BinaryTreeLong_IsEmpty(const BinaryTreeLong *tree)
{
    return tree == NULL || tree->root == NULL;
}

/* Besucht alle Werte: Wurzel, links, rechts. */
void BinaryTreeLong_Preorder(const BinaryTreeLong *tree, BinaryTreeVisitFnLong visit, void *context)
{
    if (tree != NULL && visit != NULL)
    {
        BinaryTreeLong_WalkPreorder(tree->root, visit, context);
    }
}

/* Besucht alle Werte: links, Wurzel, rechts. */
void BinaryTreeLong_Inorder(const BinaryTreeLong *tree, BinaryTreeVisitFnLong visit, void *context)
{
    if (tree != NULL && visit != NULL)
    {
        BinaryTreeLong_WalkInorder(tree->root, visit, context);
    }
}

/* Besucht alle Werte: links, rechts, Wurzel. */
void BinaryTreeLong_Postorder(const BinaryTreeLong *tree, BinaryTreeVisitFnLong visit, void *context)
{
    if (tree != NULL && visit != NULL)
    {
        BinaryTreeLong_WalkPostorder(tree->root, visit, context);
    }
}

/* Gibt alle Knoten iterativ frei (kein Stack-Ueberlauf bei sehr tiefen Baeumen). */
void BinaryTreeLong_Clear(BinaryTreeLong *tree)
{
    if (tree == NULL)
    {
        return;
    }

    BinaryTreeNodeLong *current = tree->root;

    while (current != NULL)
    {
        if (current->left != NULL)
        {
            current = current->left;
        }
        else if (current->right != NULL)
        {
            current = current->right;
        }
        else
        {
            BinaryTreeNodeLong *parent = current->parent;

            if (parent != NULL)
            {
                if (parent->left == current)
                {
                    parent->left = NULL;
                }
                else
                {
                    parent->right = NULL;
                }
            }

            free(current);

            current = parent;
        }
    }

    tree->root = NULL;
    tree->size = 0;
}

/* Gibt den ganzen Baum frei (wie Clear). */
void BinaryTreeLong_Free(BinaryTreeLong *tree)
{
    BinaryTreeLong_Clear(tree);
}

/* =========================================================
   BLOOM FILTER
   ========================================================= */

/* Interner Helfer: erste Hashfunktion (Bit-Mischer). */
static uint64_t BloomFilterLong_Hash1(long value)
{
    uint64_t hash = (uint64_t)value;

    hash ^= hash >> 33;
    hash *= 0xff51afd7ed558ccdULL;
    hash ^= hash >> 33;
    hash *= 0xc4ceb9fe1a85ec53ULL;
    hash ^= hash >> 33;

    return hash;
}

/* Interner Helfer: zweite Hashfunktion (immer ungerade). */
static uint64_t BloomFilterLong_Hash2(long value)
{
    uint64_t hash = (uint64_t)value;

    hash ^= hash >> 30;
    hash *= 0xbf58476d1ce4e5b9ULL;
    hash ^= hash >> 27;
    hash *= 0x94d049bb133111ebULL;
    hash ^= hash >> 31;

    return hash | 1ULL;
}

/* Interner Helfer: Bitposition fuer die i-te Hashfunktion (Double Hashing). */
static size_t BloomFilterLong_BitIndex(const BloomFilterLong *filter, long value, size_t i)
{
    uint64_t combined = (uint64_t)BloomFilterLong_Hash1(value) +
                        (uint64_t)i * (uint64_t)BloomFilterLong_Hash2(value);

    return (size_t)(combined % (uint64_t)filter->bit_count);
}

/* Initialisiert den Filter; bei Fehler bleibt er leer und Free ist sicher. */
bool BloomFilterLong_Init(BloomFilterLong *filter, size_t bit_count, size_t hash_count)
{
    if (filter == NULL)
    {
        return false;
    }

    filter->bits = NULL;
    filter->bit_count = 0;
    filter->hash_count = 0;
    filter->item_count = 0;

    if (bit_count == 0 || hash_count == 0)
    {
        return false;
    }

    size_t byte_count = bit_count / 8 + (bit_count % 8 != 0 ? 1 : 0);

    filter->bits = calloc(byte_count, sizeof(unsigned char));

    if (filter->bits == NULL)
    {
        return false;
    }

    filter->bit_count = bit_count;
    filter->hash_count = hash_count;

    return true;
}

/* Fuegt value hinzu, indem alle zugehoerigen Bits gesetzt werden. */
bool BloomFilterLong_Add(BloomFilterLong *filter, long value)
{
    if (filter == NULL || filter->bits == NULL)
    {
        return false;
    }

    for (size_t i = 0; i < filter->hash_count; i++)
    {
        size_t bit = BloomFilterLong_BitIndex(filter, value, i);

        filter->bits[bit / 8] |= (unsigned char)(1U << (bit % 8));
    }

    filter->item_count++;

    return true;
}

/* false = sicher nicht enthalten, true = vielleicht enthalten. */
bool BloomFilterLong_MightContain(const BloomFilterLong *filter, long value)
{
    if (filter == NULL || filter->bits == NULL)
    {
        return false;
    }

    for (size_t i = 0; i < filter->hash_count; i++)
    {
        size_t bit = BloomFilterLong_BitIndex(filter, value, i);

        if ((filter->bits[bit / 8] & (unsigned char)(1U << (bit % 8))) == 0)
        {
            return false;
        }
    }

    return true;
}

/* Gibt die Anzahl der Bits zurueck. */
size_t BloomFilterLong_GetBitCount(const BloomFilterLong *filter)
{
    return filter == NULL ? 0 : filter->bit_count;
}

/* Gibt die Anzahl der Hashfunktionen zurueck. */
size_t BloomFilterLong_GetHashCount(const BloomFilterLong *filter)
{
    return filter == NULL ? 0 : filter->hash_count;
}

/* Gibt die Anzahl der hinzugefuegten Elemente zurueck. */
size_t BloomFilterLong_GetItemCount(const BloomFilterLong *filter)
{
    return filter == NULL ? 0 : filter->item_count;
}

/* Setzt alle Bits zurueck. */
void BloomFilterLong_Clear(BloomFilterLong *filter)
{
    if (filter == NULL || filter->bits == NULL)
    {
        return;
    }

    size_t byte_count = filter->bit_count / 8 + (filter->bit_count % 8 != 0 ? 1 : 0);

    memset(filter->bits, 0, byte_count);

    filter->item_count = 0;
}

/* Gibt den Speicher frei. */
void BloomFilterLong_Free(BloomFilterLong *filter)
{
    if (filter == NULL)
    {
        return;
    }

    free(filter->bits);

    filter->bits = NULL;
    filter->bit_count = 0;
    filter->hash_count = 0;
    filter->item_count = 0;
}

/* ======================================================================
   Datentyp float  (Namensendung "Float")
   ====================================================================== */

/* =========================================================
   DYNAMIC ARRAY
   ========================================================= */

/* Initialisiert das Array; bei Fehler bleibt es in einem gueltigen, leeren Zustand. */
bool DynamicArrayFloat_Init(DynamicArrayFloat *array, size_t capacity, DsGrowth growth)
{
    if (array == NULL)
    {
        return false;
    }

    array->data = NULL;
    array->count = 0;
    array->capacity = 0;
    array->growth = DS_GROWTH_DOUBLE;

    if (!ds_growth_valid(growth))
    {
        return false;
    }

    bool ok;
    array->data = ds_alloc(capacity, sizeof(float), &ok);

    if (!ok)
    {
        return false;
    }

    array->capacity = capacity;
    array->growth = growth;

    return true;
}

/* Interner Helfer: sorgt dafuer, dass mindestens ein Platz frei ist. */
static bool DynamicArrayFloat_EnsureSpace(DynamicArrayFloat *array)
{
    if (array->count < array->capacity)
    {
        return true;
    }

    void *temp = ds_grow(array->data, &array->capacity, array->growth, sizeof(float));

    if (temp == NULL)
    {
        return false;
    }

    array->data = temp;

    return true;
}

/* Haengt value am Ende an. */
bool DynamicArrayFloat_Push(DynamicArrayFloat *array, float value)
{
    if (array == NULL || !DynamicArrayFloat_EnsureSpace(array))
    {
        return false;
    }

    array->data[array->count] = value;
    array->count++;

    return true;
}

/* Entfernt das letzte Element und liefert es in *value. */
bool DynamicArrayFloat_Pop(DynamicArrayFloat *array, float *value)
{
    if (array == NULL || value == NULL || array->count == 0)
    {
        return false;
    }

    array->count--;
    *value = array->data[array->count];

    return true;
}

/* Fuegt value an Position index ein und verschiebt die Folgeelemente. */
bool DynamicArrayFloat_Insert(DynamicArrayFloat *array, size_t index, float value)
{
    if (array == NULL || index > array->count || !DynamicArrayFloat_EnsureSpace(array))
    {
        return false;
    }

    if (index < array->count)
    {
        memmove(&array->data[index + 1],
                &array->data[index],
                (array->count - index) * sizeof(float));
    }

    array->data[index] = value;
    array->count++;

    return true;
}

/* Entfernt das Element an Position index und schliesst die Luecke. */
bool DynamicArrayFloat_Remove(DynamicArrayFloat *array, size_t index)
{
    if (array == NULL || index >= array->count)
    {
        return false;
    }

    memmove(&array->data[index],
            &array->data[index + 1],
            (array->count - index - 1) * sizeof(float));

    array->count--;

    return true;
}

/* Liest das Element an Position index. */
bool DynamicArrayFloat_Get(const DynamicArrayFloat *array, size_t index, float *value)
{
    if (array == NULL || value == NULL || index >= array->count)
    {
        return false;
    }

    *value = array->data[index];

    return true;
}

/* Ueberschreibt das Element an Position index. */
bool DynamicArrayFloat_Set(DynamicArrayFloat *array, size_t index, float value)
{
    if (array == NULL || index >= array->count)
    {
        return false;
    }

    array->data[index] = value;

    return true;
}

/* Gibt die Anzahl der Elemente zurueck. */
size_t DynamicArrayFloat_GetCount(const DynamicArrayFloat *array)
{
    return array == NULL ? 0 : array->count;
}

/* Gibt die Kapazitaet zurueck. */
size_t DynamicArrayFloat_GetCapacity(const DynamicArrayFloat *array)
{
    return array == NULL ? 0 : array->capacity;
}

/* Setzt die Elementanzahl auf 0, der Speicher bleibt erhalten. */
void DynamicArrayFloat_Clear(DynamicArrayFloat *array)
{
    if (array != NULL)
    {
        array->count = 0;
    }
}

/* Gibt den Speicher frei und setzt die Struktur zurueck. */
void DynamicArrayFloat_Free(DynamicArrayFloat *array)
{
    if (array == NULL)
    {
        return;
    }

    free(array->data);

    array->data = NULL;
    array->count = 0;
    array->capacity = 0;
}

/* =========================================================
   LINKED LIST
   ========================================================= */

/* Interner Helfer: legt einen neuen Knoten an. */
static LinkedListNodeFloat *LinkedListFloat_NewNode(float value)
{
    LinkedListNodeFloat *node = malloc(sizeof(LinkedListNodeFloat));

    if (node == NULL)
    {
        return NULL;
    }

    node->value = value;
    node->next = NULL;

    return node;
}

/* Interner Helfer: liefert den Knoten an Position index (index muss gueltig sein). */
static LinkedListNodeFloat *LinkedListFloat_NodeAt(const LinkedListFloat *list, size_t index)
{
    LinkedListNodeFloat *current = list->head;

    for (size_t i = 0; i < index; i++)
    {
        current = current->next;
    }

    return current;
}

/* Initialisiert eine leere Liste. */
void LinkedListFloat_Init(LinkedListFloat *list)
{
    if (list == NULL)
    {
        return;
    }

    list->head = NULL;
    list->tail = NULL;
    list->size = 0;
}

/* Fuegt value vorn ein. */
bool LinkedListFloat_PushFront(LinkedListFloat *list, float value)
{
    if (list == NULL)
    {
        return false;
    }

    LinkedListNodeFloat *node = LinkedListFloat_NewNode(value);

    if (node == NULL)
    {
        return false;
    }

    node->next = list->head;
    list->head = node;

    if (list->tail == NULL)
    {
        list->tail = node;
    }

    list->size++;

    return true;
}

/* Fuegt value hinten ein (ueber den tail-Zeiger in O(1)). */
bool LinkedListFloat_PushBack(LinkedListFloat *list, float value)
{
    if (list == NULL)
    {
        return false;
    }

    LinkedListNodeFloat *node = LinkedListFloat_NewNode(value);

    if (node == NULL)
    {
        return false;
    }

    if (list->tail == NULL)
    {
        list->head = node;
    }
    else
    {
        list->tail->next = node;
    }

    list->tail = node;
    list->size++;

    return true;
}

/* Fuegt value an Position index ein. */
bool LinkedListFloat_Insert(LinkedListFloat *list, size_t index, float value)
{
    if (list == NULL || index > list->size)
    {
        return false;
    }

    if (index == 0)
    {
        return LinkedListFloat_PushFront(list, value);
    }

    if (index == list->size)
    {
        return LinkedListFloat_PushBack(list, value);
    }

    LinkedListNodeFloat *node = LinkedListFloat_NewNode(value);

    if (node == NULL)
    {
        return false;
    }

    LinkedListNodeFloat *previous = LinkedListFloat_NodeAt(list, index - 1);

    node->next = previous->next;
    previous->next = node;
    list->size++;

    return true;
}

/* Entfernt das Element an Position index und pflegt head und tail. */
bool LinkedListFloat_Remove(LinkedListFloat *list, size_t index)
{
    if (list == NULL || index >= list->size)
    {
        return false;
    }

    LinkedListNodeFloat *removed;

    if (index == 0)
    {
        removed = list->head;
        list->head = removed->next;

        if (list->head == NULL)
        {
            list->tail = NULL;
        }
    }
    else
    {
        LinkedListNodeFloat *previous = LinkedListFloat_NodeAt(list, index - 1);

        removed = previous->next;
        previous->next = removed->next;

        if (removed == list->tail)
        {
            list->tail = previous;
        }
    }

    free(removed);
    list->size--;

    return true;
}

/* Liest das Element an Position index. */
bool LinkedListFloat_Get(const LinkedListFloat *list, size_t index, float *value)
{
    if (list == NULL || value == NULL || index >= list->size)
    {
        return false;
    }

    *value = LinkedListFloat_NodeAt(list, index)->value;

    return true;
}

/* Ueberschreibt das Element an Position index. */
bool LinkedListFloat_Set(LinkedListFloat *list, size_t index, float value)
{
    if (list == NULL || index >= list->size)
    {
        return false;
    }

    LinkedListFloat_NodeAt(list, index)->value = value;

    return true;
}

/* Sucht den Wert und gibt seinen Index zurueck, sonst -1. */
ptrdiff_t LinkedListFloat_IndexOf(const LinkedListFloat *list, float value)
{
    if (list == NULL)
    {
        return -1;
    }

    const LinkedListNodeFloat *current = list->head;
    ptrdiff_t index = 0;

    while (current != NULL)
    {
        if (current->value == value)
        {
            return index;
        }

        current = current->next;
        index++;
    }

    return -1;
}

/* true, wenn der Wert vorkommt. */
bool LinkedListFloat_Contains(const LinkedListFloat *list, float value)
{
    return LinkedListFloat_IndexOf(list, value) != -1;
}

/* Gibt die Anzahl der Elemente zurueck. */
size_t LinkedListFloat_GetCount(const LinkedListFloat *list)
{
    return list == NULL ? 0 : list->size;
}

/* Gibt alle Knoten frei. */
void LinkedListFloat_Clear(LinkedListFloat *list)
{
    if (list == NULL)
    {
        return;
    }

    LinkedListNodeFloat *current = list->head;

    while (current != NULL)
    {
        LinkedListNodeFloat *next = current->next;

        free(current);

        current = next;
    }

    list->head = NULL;
    list->tail = NULL;
    list->size = 0;
}

/* Gibt alle Knoten frei (wie Clear). */
void LinkedListFloat_Free(LinkedListFloat *list)
{
    LinkedListFloat_Clear(list);
}

/* =========================================================
   STACK
   ========================================================= */

/* Initialisiert den Stack; bei Fehler bleibt er in einem gueltigen, leeren Zustand. */
bool StackFloat_Init(StackFloat *stack, size_t capacity, DsGrowth growth)
{
    if (stack == NULL)
    {
        return false;
    }

    stack->data = NULL;
    stack->count = 0;
    stack->capacity = 0;
    stack->growth = DS_GROWTH_DOUBLE;

    if (!ds_growth_valid(growth))
    {
        return false;
    }

    bool ok;
    stack->data = ds_alloc(capacity, sizeof(float), &ok);

    if (!ok)
    {
        return false;
    }

    stack->capacity = capacity;
    stack->growth = growth;

    return true;
}

/* Legt value oben auf den Stack und waechst bei Bedarf. */
bool StackFloat_Push(StackFloat *stack, float value)
{
    if (stack == NULL)
    {
        return false;
    }

    if (stack->count == stack->capacity)
    {
        void *temp = ds_grow(stack->data, &stack->capacity, stack->growth, sizeof(float));

        if (temp == NULL)
        {
            return false;
        }

        stack->data = temp;
    }

    stack->data[stack->count] = value;
    stack->count++;

    return true;
}

/* Nimmt das oberste Element herunter. */
bool StackFloat_Pop(StackFloat *stack, float *value)
{
    if (stack == NULL || value == NULL || stack->count == 0)
    {
        return false;
    }

    stack->count--;
    *value = stack->data[stack->count];

    return true;
}

/* Liest das oberste Element ohne Entfernen. */
bool StackFloat_Peek(const StackFloat *stack, float *value)
{
    if (stack == NULL || value == NULL || stack->count == 0)
    {
        return false;
    }

    *value = stack->data[stack->count - 1];

    return true;
}

/* true, wenn der Stack leer ist (auch bei NULL). */
bool StackFloat_IsEmpty(const StackFloat *stack)
{
    return stack == NULL || stack->count == 0;
}

/* Gibt die Anzahl der Elemente zurueck. */
size_t StackFloat_GetCount(const StackFloat *stack)
{
    return stack == NULL ? 0 : stack->count;
}

/* Leert den Stack, der Speicher bleibt erhalten. */
void StackFloat_Clear(StackFloat *stack)
{
    if (stack != NULL)
    {
        stack->count = 0;
    }
}

/* Gibt den Speicher frei. */
void StackFloat_Free(StackFloat *stack)
{
    if (stack == NULL)
    {
        return;
    }

    free(stack->data);

    stack->data = NULL;
    stack->count = 0;
    stack->capacity = 0;
}

/* =========================================================
   QUEUE
   ========================================================= */

/* Initialisiert die Queue; bei Fehler bleibt sie in einem gueltigen, leeren Zustand. */
bool QueueFloat_Init(QueueFloat *queue, size_t capacity, DsGrowth growth)
{
    if (queue == NULL)
    {
        return false;
    }

    queue->data = NULL;
    queue->front = 0;
    queue->rear = 0;
    queue->count = 0;
    queue->capacity = 0;
    queue->growth = DS_GROWTH_DOUBLE;

    if (!ds_growth_valid(growth))
    {
        return false;
    }

    bool ok;
    queue->data = ds_alloc(capacity, sizeof(float), &ok);

    if (!ok)
    {
        return false;
    }

    queue->capacity = capacity;
    queue->growth = growth;

    return true;
}

/* Interner Helfer: vergroessert den Ringpuffer, wenn er voll ist, und ordnet die Elemente neu. */
static bool QueueFloat_EnsureSpace(QueueFloat *queue)
{
    if (queue->count < queue->capacity)
    {
        return true;
    }

    size_t newCapacity;

    if (!ds_next_capacity(queue->capacity, queue->growth, sizeof(float), &newCapacity))
    {
        return false;
    }

    float *newData = malloc(newCapacity * sizeof(float));

    if (newData == NULL)
    {
        return false;
    }

    for (size_t i = 0; i < queue->count; i++)
    {
        newData[i] = queue->data[(queue->front + i) % queue->capacity];
    }

    free(queue->data);

    queue->data = newData;
    queue->capacity = newCapacity;
    queue->front = 0;
    queue->rear = queue->count;

    return true;
}

/* Haengt value hinten an. */
bool QueueFloat_Enqueue(QueueFloat *queue, float value)
{
    if (queue == NULL || !QueueFloat_EnsureSpace(queue))
    {
        return false;
    }

    queue->data[queue->rear] = value;
    queue->rear = (queue->rear + 1) % queue->capacity;
    queue->count++;

    return true;
}

/* Entfernt das vorderste Element. */
bool QueueFloat_Dequeue(QueueFloat *queue, float *value)
{
    if (queue == NULL || value == NULL || queue->count == 0)
    {
        return false;
    }

    *value = queue->data[queue->front];
    queue->front = (queue->front + 1) % queue->capacity;
    queue->count--;

    return true;
}

/* Liest das vorderste Element ohne Entfernen. */
bool QueueFloat_Peek(const QueueFloat *queue, float *value)
{
    if (queue == NULL || value == NULL || queue->count == 0)
    {
        return false;
    }

    *value = queue->data[queue->front];

    return true;
}

/* true, wenn die Queue leer ist (auch bei NULL). */
bool QueueFloat_IsEmpty(const QueueFloat *queue)
{
    return queue == NULL || queue->count == 0;
}

/* Gibt die Anzahl der Elemente zurueck. */
size_t QueueFloat_GetCount(const QueueFloat *queue)
{
    return queue == NULL ? 0 : queue->count;
}

/* Leert die Queue, der Speicher bleibt erhalten. */
void QueueFloat_Clear(QueueFloat *queue)
{
    if (queue == NULL)
    {
        return;
    }

    queue->front = 0;
    queue->rear = 0;
    queue->count = 0;
}

/* Gibt den Speicher frei. */
void QueueFloat_Free(QueueFloat *queue)
{
    if (queue == NULL)
    {
        return;
    }

    free(queue->data);

    queue->data = NULL;
    queue->front = 0;
    queue->rear = 0;
    queue->count = 0;
    queue->capacity = 0;
}

/* =========================================================
   HEAP
   ========================================================= */

/* Interner Helfer: true, wenn a im aktuellen Modus vor b stehen muss. */
static bool HeapFloat_HasHigherPriority(const HeapFloat *heap, float a, float b)
{
    return heap->mode == HEAP_MIN ? a < b : a > b;
}

/* Initialisiert den Heap; bei Fehler bleibt er in einem gueltigen, leeren Zustand. */
bool HeapFloat_Init(HeapFloat *heap, size_t capacity, HeapMode mode, DsGrowth growth)
{
    if (heap == NULL)
    {
        return false;
    }

    heap->data = NULL;
    heap->size = 0;
    heap->capacity = 0;
    heap->mode = HEAP_MAX;
    heap->growth = DS_GROWTH_DOUBLE;

    if (!ds_growth_valid(growth) || (mode != HEAP_MIN && mode != HEAP_MAX))
    {
        return false;
    }

    bool ok;
    heap->data = ds_alloc(capacity, sizeof(float), &ok);

    if (!ok)
    {
        return false;
    }

    heap->capacity = capacity;
    heap->mode = mode;
    heap->growth = growth;

    return true;
}

/* Fuegt value ein und schiebt es nach oben, bis die Heap-Eigenschaft gilt. */
bool HeapFloat_Push(HeapFloat *heap, float value)
{
    if (heap == NULL)
    {
        return false;
    }

    if (heap->size == heap->capacity)
    {
        void *temp = ds_grow(heap->data, &heap->capacity, heap->growth, sizeof(float));

        if (temp == NULL)
        {
            return false;
        }

        heap->data = temp;
    }

    size_t index = heap->size;

    heap->data[index] = value;
    heap->size++;

    while (index > 0)
    {
        size_t parent = (index - 1) / 2;

        if (!HeapFloat_HasHigherPriority(heap, heap->data[index], heap->data[parent]))
        {
            break;
        }

        float temp = heap->data[index];
        heap->data[index] = heap->data[parent];
        heap->data[parent] = temp;

        index = parent;
    }

    return true;
}

/* Entfernt das oberste Element und laesst das letzte nach unten sinken. */
bool HeapFloat_Pop(HeapFloat *heap, float *value)
{
    if (heap == NULL || value == NULL || heap->size == 0)
    {
        return false;
    }

    *value = heap->data[0];

    heap->size--;

    if (heap->size == 0)
    {
        return true;
    }

    heap->data[0] = heap->data[heap->size];

    size_t index = 0;

    while (true)
    {
        size_t left = index * 2 + 1;
        size_t right = left + 1;
        size_t best = index;

        if (left < heap->size &&
            HeapFloat_HasHigherPriority(heap, heap->data[left], heap->data[best]))
        {
            best = left;
        }

        if (right < heap->size &&
            HeapFloat_HasHigherPriority(heap, heap->data[right], heap->data[best]))
        {
            best = right;
        }

        if (best == index)
        {
            break;
        }

        float temp = heap->data[index];
        heap->data[index] = heap->data[best];
        heap->data[best] = temp;

        index = best;
    }

    return true;
}

/* Liest das oberste Element ohne Entfernen. */
bool HeapFloat_Peek(const HeapFloat *heap, float *value)
{
    if (heap == NULL || value == NULL || heap->size == 0)
    {
        return false;
    }

    *value = heap->data[0];

    return true;
}

/* true, wenn der Heap leer ist (auch bei NULL). */
bool HeapFloat_IsEmpty(const HeapFloat *heap)
{
    return heap == NULL || heap->size == 0;
}

/* Gibt die Anzahl der Elemente zurueck. */
size_t HeapFloat_GetCount(const HeapFloat *heap)
{
    return heap == NULL ? 0 : heap->size;
}

/* Leert den Heap, der Speicher bleibt erhalten. */
void HeapFloat_Clear(HeapFloat *heap)
{
    if (heap != NULL)
    {
        heap->size = 0;
    }
}

/* Gibt den Speicher frei. */
void HeapFloat_Free(HeapFloat *heap)
{
    if (heap == NULL)
    {
        return;
    }

    free(heap->data);

    heap->data = NULL;
    heap->size = 0;
    heap->capacity = 0;
}

/* =========================================================
   PRIORITY QUEUE
   ========================================================= */

/* Interner Helfer: true, wenn a vor b herauskommen muss (Prioritaet, bei Gleichstand der aeltere). */
static bool PriorityQueueFloat_Before(const PriorityQueueFloat *queue,
                                 const PriorityQueueNodeFloat *a,
                                 const PriorityQueueNodeFloat *b)
{
    if (a->priority != b->priority)
    {
        return queue->mode == HEAP_MIN ? a->priority < b->priority
                                       : a->priority > b->priority;
    }

    return a->order < b->order;
}

/* Interner Helfer: vertauscht zwei Knoten. */
static void PriorityQueueFloat_Swap(PriorityQueueNodeFloat *a, PriorityQueueNodeFloat *b)
{
    PriorityQueueNodeFloat temp = *a;
    *a = *b;
    *b = temp;
}

/* Initialisiert die Queue; bei Fehler bleibt sie in einem gueltigen, leeren Zustand. */
bool PriorityQueueFloat_Init(PriorityQueueFloat *queue, size_t capacity, HeapMode mode, DsGrowth growth)
{
    if (queue == NULL)
    {
        return false;
    }

    queue->data = NULL;
    queue->size = 0;
    queue->capacity = 0;
    queue->nextOrder = 0;
    queue->mode = HEAP_MAX;
    queue->growth = DS_GROWTH_DOUBLE;

    if (!ds_growth_valid(growth) || (mode != HEAP_MIN && mode != HEAP_MAX))
    {
        return false;
    }

    bool ok;
    queue->data = ds_alloc(capacity, sizeof(PriorityQueueNodeFloat), &ok);

    if (!ok)
    {
        return false;
    }

    queue->capacity = capacity;
    queue->mode = mode;
    queue->growth = growth;

    return true;
}

/* Fuegt value mit priority ein und sortiert es per Heap-Schritt nach oben. */
bool PriorityQueueFloat_Enqueue(PriorityQueueFloat *queue, float value, float priority)
{
    if (queue == NULL)
    {
        return false;
    }

    if (queue->size == queue->capacity)
    {
        void *temp = ds_grow(queue->data, &queue->capacity, queue->growth,
                             sizeof(PriorityQueueNodeFloat));

        if (temp == NULL)
        {
            return false;
        }

        queue->data = temp;
    }

    size_t index = queue->size;

    queue->data[index].value = value;
    queue->data[index].priority = priority;
    queue->data[index].order = queue->nextOrder++;
    queue->size++;

    while (index > 0)
    {
        size_t parent = (index - 1) / 2;

        if (!PriorityQueueFloat_Before(queue, &queue->data[index], &queue->data[parent]))
        {
            break;
        }

        PriorityQueueFloat_Swap(&queue->data[index], &queue->data[parent]);

        index = parent;
    }

    return true;
}

/* Entfernt das wichtigste Element und laesst das letzte nach unten sinken. */
bool PriorityQueueFloat_Dequeue(PriorityQueueFloat *queue, float *value, float *priority)
{
    if (queue == NULL || value == NULL || queue->size == 0)
    {
        return false;
    }

    *value = queue->data[0].value;

    if (priority != NULL)
    {
        *priority = queue->data[0].priority;
    }

    queue->size--;

    if (queue->size == 0)
    {
        return true;
    }

    queue->data[0] = queue->data[queue->size];

    size_t index = 0;

    while (true)
    {
        size_t left = index * 2 + 1;
        size_t right = left + 1;
        size_t best = index;

        if (left < queue->size &&
            PriorityQueueFloat_Before(queue, &queue->data[left], &queue->data[best]))
        {
            best = left;
        }

        if (right < queue->size &&
            PriorityQueueFloat_Before(queue, &queue->data[right], &queue->data[best]))
        {
            best = right;
        }

        if (best == index)
        {
            break;
        }

        PriorityQueueFloat_Swap(&queue->data[index], &queue->data[best]);

        index = best;
    }

    return true;
}

/* Liest das wichtigste Element ohne Entfernen. */
bool PriorityQueueFloat_Peek(const PriorityQueueFloat *queue, float *value, float *priority)
{
    if (queue == NULL || value == NULL || queue->size == 0)
    {
        return false;
    }

    *value = queue->data[0].value;

    if (priority != NULL)
    {
        *priority = queue->data[0].priority;
    }

    return true;
}

/* true, wenn die Queue leer ist (auch bei NULL). */
bool PriorityQueueFloat_IsEmpty(const PriorityQueueFloat *queue)
{
    return queue == NULL || queue->size == 0;
}

/* Gibt die Anzahl der Elemente zurueck. */
size_t PriorityQueueFloat_GetCount(const PriorityQueueFloat *queue)
{
    return queue == NULL ? 0 : queue->size;
}

/* Leert die Queue, der Speicher bleibt erhalten. */
void PriorityQueueFloat_Clear(PriorityQueueFloat *queue)
{
    if (queue == NULL)
    {
        return;
    }

    queue->size = 0;
    queue->nextOrder = 0;
}

/* Gibt den Speicher frei. */
void PriorityQueueFloat_Free(PriorityQueueFloat *queue)
{
    if (queue == NULL)
    {
        return;
    }

    free(queue->data);

    queue->data = NULL;
    queue->size = 0;
    queue->capacity = 0;
    queue->nextOrder = 0;
}

/* =========================================================
   DOUBLY LINKED LIST
   ========================================================= */

/* Interner Helfer: liefert den Knoten an Position index und startet vom naeheren Ende. */
static DoublyLinkedListNodeFloat *DoublyLinkedListFloat_NodeAt(const DoublyLinkedListFloat *list, size_t index)
{
    DoublyLinkedListNodeFloat *current;

    if (index < list->size / 2)
    {
        current = list->head;

        for (size_t i = 0; i < index; i++)
        {
            current = current->next;
        }
    }
    else
    {
        current = list->tail;

        for (size_t i = list->size - 1; i > index; i--)
        {
            current = current->prev;
        }
    }

    return current;
}

/* Initialisiert eine leere Liste. */
void DoublyLinkedListFloat_Init(DoublyLinkedListFloat *list)
{
    if (list == NULL)
    {
        return;
    }

    list->head = NULL;
    list->tail = NULL;
    list->size = 0;
}

/* Fuegt value vorn ein. */
bool DoublyLinkedListFloat_PushFront(DoublyLinkedListFloat *list, float value)
{
    if (list == NULL)
    {
        return false;
    }

    DoublyLinkedListNodeFloat *node = malloc(sizeof(DoublyLinkedListNodeFloat));

    if (node == NULL)
    {
        return false;
    }

    node->value = value;
    node->prev = NULL;
    node->next = list->head;

    if (list->head != NULL)
    {
        list->head->prev = node;
    }
    else
    {
        list->tail = node;
    }

    list->head = node;
    list->size++;

    return true;
}

/* Fuegt value hinten ein. */
bool DoublyLinkedListFloat_PushBack(DoublyLinkedListFloat *list, float value)
{
    if (list == NULL)
    {
        return false;
    }

    DoublyLinkedListNodeFloat *node = malloc(sizeof(DoublyLinkedListNodeFloat));

    if (node == NULL)
    {
        return false;
    }

    node->value = value;
    node->prev = list->tail;
    node->next = NULL;

    if (list->tail != NULL)
    {
        list->tail->next = node;
    }
    else
    {
        list->head = node;
    }

    list->tail = node;
    list->size++;

    return true;
}

/* Fuegt value an Position index ein. */
bool DoublyLinkedListFloat_Insert(DoublyLinkedListFloat *list, size_t index, float value)
{
    if (list == NULL || index > list->size)
    {
        return false;
    }

    if (index == 0)
    {
        return DoublyLinkedListFloat_PushFront(list, value);
    }

    if (index == list->size)
    {
        return DoublyLinkedListFloat_PushBack(list, value);
    }

    DoublyLinkedListNodeFloat *node = malloc(sizeof(DoublyLinkedListNodeFloat));

    if (node == NULL)
    {
        return false;
    }

    DoublyLinkedListNodeFloat *current = DoublyLinkedListFloat_NodeAt(list, index);

    node->value = value;
    node->prev = current->prev;
    node->next = current;

    current->prev->next = node;
    current->prev = node;

    list->size++;

    return true;
}

/* Entfernt das Element an Position index. */
bool DoublyLinkedListFloat_Remove(DoublyLinkedListFloat *list, size_t index)
{
    if (list == NULL || index >= list->size)
    {
        return false;
    }

    DoublyLinkedListNodeFloat *current = DoublyLinkedListFloat_NodeAt(list, index);

    if (current->prev != NULL)
    {
        current->prev->next = current->next;
    }
    else
    {
        list->head = current->next;
    }

    if (current->next != NULL)
    {
        current->next->prev = current->prev;
    }
    else
    {
        list->tail = current->prev;
    }

    free(current);
    list->size--;

    return true;
}

/* Ueberschreibt das Element an Position index. */
bool DoublyLinkedListFloat_Set(DoublyLinkedListFloat *list, size_t index, float value)
{
    if (list == NULL || index >= list->size)
    {
        return false;
    }

    DoublyLinkedListFloat_NodeAt(list, index)->value = value;

    return true;
}

/* Liest das Element an Position index. */
bool DoublyLinkedListFloat_Get(const DoublyLinkedListFloat *list, size_t index, float *value)
{
    if (list == NULL || value == NULL || index >= list->size)
    {
        return false;
    }

    *value = DoublyLinkedListFloat_NodeAt(list, index)->value;

    return true;
}

/* Sucht den Wert und gibt seinen Index zurueck, sonst -1. */
ptrdiff_t DoublyLinkedListFloat_IndexOf(const DoublyLinkedListFloat *list, float value)
{
    if (list == NULL)
    {
        return -1;
    }

    const DoublyLinkedListNodeFloat *current = list->head;
    ptrdiff_t index = 0;

    while (current != NULL)
    {
        if (current->value == value)
        {
            return index;
        }

        current = current->next;
        index++;
    }

    return -1;
}

/* true, wenn der Wert vorkommt. */
bool DoublyLinkedListFloat_Contains(const DoublyLinkedListFloat *list, float value)
{
    return DoublyLinkedListFloat_IndexOf(list, value) != -1;
}

/* Gibt die Anzahl der Elemente zurueck. */
size_t DoublyLinkedListFloat_GetCount(const DoublyLinkedListFloat *list)
{
    return list == NULL ? 0 : list->size;
}

/* Gibt alle Knoten frei. */
void DoublyLinkedListFloat_Clear(DoublyLinkedListFloat *list)
{
    if (list == NULL)
    {
        return;
    }

    DoublyLinkedListNodeFloat *current = list->head;

    while (current != NULL)
    {
        DoublyLinkedListNodeFloat *next = current->next;

        free(current);

        current = next;
    }

    list->head = NULL;
    list->tail = NULL;
    list->size = 0;
}

/* Gibt alle Knoten frei (wie Clear). */
void DoublyLinkedListFloat_Free(DoublyLinkedListFloat *list)
{
    DoublyLinkedListFloat_Clear(list);
}

/* =========================================================
   RING BUFFER
   ========================================================= */

/* Initialisiert den Puffer; capacity muss > 0 sein. */
bool RingBufferFloat_Init(RingBufferFloat *buffer, size_t capacity)
{
    if (buffer == NULL)
    {
        return false;
    }

    buffer->data = NULL;
    buffer->head = 0;
    buffer->tail = 0;
    buffer->count = 0;
    buffer->capacity = 0;

    if (capacity == 0)
    {
        return false;
    }

    bool ok;
    buffer->data = ds_alloc(capacity, sizeof(float), &ok);

    if (!ok)
    {
        return false;
    }

    buffer->capacity = capacity;

    return true;
}

/* Schreibt value ans Ende; false, wenn voll. */
bool RingBufferFloat_Write(RingBufferFloat *buffer, float value)
{
    if (buffer == NULL || buffer->data == NULL || buffer->count == buffer->capacity)
    {
        return false;
    }

    buffer->data[buffer->tail] = value;
    buffer->tail = (buffer->tail + 1) % buffer->capacity;
    buffer->count++;

    return true;
}

/* Liest und entfernt das aelteste Element. */
bool RingBufferFloat_Read(RingBufferFloat *buffer, float *value)
{
    if (buffer == NULL || buffer->data == NULL || value == NULL || buffer->count == 0)
    {
        return false;
    }

    *value = buffer->data[buffer->head];
    buffer->head = (buffer->head + 1) % buffer->capacity;
    buffer->count--;

    return true;
}

/* Liest das aelteste Element ohne Entfernen. */
bool RingBufferFloat_Peek(const RingBufferFloat *buffer, float *value)
{
    if (buffer == NULL || buffer->data == NULL || value == NULL || buffer->count == 0)
    {
        return false;
    }

    *value = buffer->data[buffer->head];

    return true;
}

/* true, wenn der Puffer leer ist (auch bei NULL). */
bool RingBufferFloat_IsEmpty(const RingBufferFloat *buffer)
{
    return buffer == NULL || buffer->count == 0;
}

/* true, wenn der Puffer voll ist. */
bool RingBufferFloat_IsFull(const RingBufferFloat *buffer)
{
    return buffer != NULL && buffer->count == buffer->capacity;
}

/* Gibt die Anzahl der Elemente zurueck. */
size_t RingBufferFloat_GetCount(const RingBufferFloat *buffer)
{
    return buffer == NULL ? 0 : buffer->count;
}

/* Gibt die Kapazitaet zurueck. */
size_t RingBufferFloat_GetCapacity(const RingBufferFloat *buffer)
{
    return buffer == NULL ? 0 : buffer->capacity;
}

/* Leert den Puffer. */
void RingBufferFloat_Clear(RingBufferFloat *buffer)
{
    if (buffer == NULL)
    {
        return;
    }

    buffer->head = 0;
    buffer->tail = 0;
    buffer->count = 0;
}

/* Gibt den Speicher frei. */
void RingBufferFloat_Free(RingBufferFloat *buffer)
{
    if (buffer == NULL)
    {
        return;
    }

    free(buffer->data);

    buffer->data = NULL;
    buffer->head = 0;
    buffer->tail = 0;
    buffer->count = 0;
    buffer->capacity = 0;
}

/* =========================================================
   DEQUE
   ========================================================= */

/* Initialisiert die Deque; capacity muss > 0 sein. */
bool DequeFloat_Init(DequeFloat *deque, size_t capacity)
{
    if (deque == NULL)
    {
        return false;
    }

    deque->data = NULL;
    deque->front = 0;
    deque->rear = 0;
    deque->count = 0;
    deque->capacity = 0;

    if (capacity == 0)
    {
        return false;
    }

    bool ok;
    deque->data = ds_alloc(capacity, sizeof(float), &ok);

    if (!ok)
    {
        return false;
    }

    deque->capacity = capacity;

    return true;
}

/* Fuegt value vorn ein; false, wenn voll. */
bool DequeFloat_PushFront(DequeFloat *deque, float value)
{
    if (deque == NULL || deque->data == NULL || deque->count == deque->capacity)
    {
        return false;
    }

    deque->front = (deque->front + deque->capacity - 1) % deque->capacity;
    deque->data[deque->front] = value;
    deque->count++;

    return true;
}

/* Fuegt value hinten ein; false, wenn voll. */
bool DequeFloat_PushBack(DequeFloat *deque, float value)
{
    if (deque == NULL || deque->data == NULL || deque->count == deque->capacity)
    {
        return false;
    }

    deque->data[deque->rear] = value;
    deque->rear = (deque->rear + 1) % deque->capacity;
    deque->count++;

    return true;
}

/* Entfernt das vordere Element. */
bool DequeFloat_PopFront(DequeFloat *deque, float *value)
{
    if (deque == NULL || deque->data == NULL || value == NULL || deque->count == 0)
    {
        return false;
    }

    *value = deque->data[deque->front];
    deque->front = (deque->front + 1) % deque->capacity;
    deque->count--;

    return true;
}

/* Entfernt das hintere Element. */
bool DequeFloat_PopBack(DequeFloat *deque, float *value)
{
    if (deque == NULL || deque->data == NULL || value == NULL || deque->count == 0)
    {
        return false;
    }

    deque->rear = (deque->rear + deque->capacity - 1) % deque->capacity;
    *value = deque->data[deque->rear];
    deque->count--;

    return true;
}

/* Liest das vordere Element ohne Entfernen. */
bool DequeFloat_PeekFront(const DequeFloat *deque, float *value)
{
    if (deque == NULL || deque->data == NULL || value == NULL || deque->count == 0)
    {
        return false;
    }

    *value = deque->data[deque->front];

    return true;
}

/* Liest das hintere Element ohne Entfernen. */
bool DequeFloat_PeekBack(const DequeFloat *deque, float *value)
{
    if (deque == NULL || deque->data == NULL || value == NULL || deque->count == 0)
    {
        return false;
    }

    *value = deque->data[(deque->rear + deque->capacity - 1) % deque->capacity];

    return true;
}

/* true, wenn die Deque leer ist (auch bei NULL). */
bool DequeFloat_IsEmpty(const DequeFloat *deque)
{
    return deque == NULL || deque->count == 0;
}

/* true, wenn die Deque voll ist. */
bool DequeFloat_IsFull(const DequeFloat *deque)
{
    return deque != NULL && deque->count == deque->capacity;
}

/* Gibt die Anzahl der Elemente zurueck. */
size_t DequeFloat_GetCount(const DequeFloat *deque)
{
    return deque == NULL ? 0 : deque->count;
}

/* Leert die Deque. */
void DequeFloat_Clear(DequeFloat *deque)
{
    if (deque == NULL)
    {
        return;
    }

    deque->front = 0;
    deque->rear = 0;
    deque->count = 0;
}

/* Gibt den Speicher frei. */
void DequeFloat_Free(DequeFloat *deque)
{
    if (deque == NULL)
    {
        return;
    }

    free(deque->data);

    deque->data = NULL;
    deque->front = 0;
    deque->rear = 0;
    deque->count = 0;
    deque->capacity = 0;
}

/* =========================================================
   TREE
   ========================================================= */

/* Interner Helfer: erzeugt einen einzelnen Knoten. */
static TreeNodeFloat *TreeFloat_CreateNode(float value)
{
    TreeNodeFloat *node = malloc(sizeof(TreeNodeFloat));

    if (node == NULL)
    {
        return NULL;
    }

    node->value = value;
    node->parent = NULL;
    node->children = NULL;
    node->childCount = 0;
    node->childCapacity = 0;

    return node;
}

/* Interner Helfer: true, wenn node zu diesem Baum gehoert (Weg nach oben, O(Tiefe)). */
static bool TreeFloat_Belongs(const TreeFloat *tree, const TreeNodeFloat *node)
{
    if (tree == NULL || tree->root == NULL || node == NULL)
    {
        return false;
    }

    while (node->parent != NULL)
    {
        node = node->parent;
    }

    return node == tree->root;
}

/* Interner Helfer: gibt node samt Unterbaum iterativ frei (ohne Rekursion) und
   liefert die Anzahl der freigegebenen Knoten. node muss bereits abgehaengt sein. */
static size_t TreeFloat_FreeSubtree(TreeNodeFloat *node)
{
    size_t freed = 0;
    TreeNodeFloat *current = node;

    while (current != NULL)
    {
        if (current->childCount > 0)
        {
            current = current->children[current->childCount - 1];
            continue;
        }

        TreeNodeFloat *parent = (current == node) ? NULL : current->parent;

        if (parent != NULL)
        {
            parent->childCount--;
        }

        free(current->children);
        free(current);
        freed++;

        current = parent;
    }

    return freed;
}

/* Initialisiert einen leeren Baum. */
void TreeFloat_Init(TreeFloat *tree)
{
    if (tree == NULL)
    {
        return;
    }

    tree->root = NULL;
    tree->size = 0;
}

/* Fuegt ein Kind unter parent ein (parent == NULL: Wurzel) und gibt den neuen Knoten zurueck. */
TreeNodeFloat *TreeFloat_AddChild(TreeFloat *tree, TreeNodeFloat *parent, float value)
{
    if (tree == NULL)
    {
        return NULL;
    }

    if (parent == NULL)
    {
        if (tree->root != NULL)
        {
            return NULL;
        }

        TreeNodeFloat *root = TreeFloat_CreateNode(value);

        if (root == NULL)
        {
            return NULL;
        }

        tree->root = root;
        tree->size = 1;

        return root;
    }

    if (!TreeFloat_Belongs(tree, parent))
    {
        return NULL;
    }

    if (parent->childCount == parent->childCapacity)
    {
        size_t newCapacity = parent->childCapacity == 0 ? 2 : parent->childCapacity * 2;

        if (parent->childCapacity > SIZE_MAX / 2 ||
            newCapacity > SIZE_MAX / sizeof(TreeNodeFloat *))
        {
            return NULL;
        }

        TreeNodeFloat **temp = realloc(parent->children, newCapacity * sizeof(TreeNodeFloat *));

        if (temp == NULL)
        {
            return NULL;
        }

        parent->children = temp;
        parent->childCapacity = newCapacity;
    }

    TreeNodeFloat *child = TreeFloat_CreateNode(value);

    if (child == NULL)
    {
        return NULL;
    }

    child->parent = parent;
    parent->children[parent->childCount] = child;
    parent->childCount++;
    tree->size++;

    return child;
}

/* Entfernt node samt Unterbaum. */
bool TreeFloat_Remove(TreeFloat *tree, TreeNodeFloat *node)
{
    if (!TreeFloat_Belongs(tree, node))
    {
        return false;
    }

    if (node == tree->root)
    {
        TreeFloat_Clear(tree);
        return true;
    }

    TreeNodeFloat *parent = node->parent;
    size_t index = 0;

    while (index < parent->childCount && parent->children[index] != node)
    {
        index++;
    }

    if (index == parent->childCount)
    {
        return false;
    }

    memmove(&parent->children[index],
            &parent->children[index + 1],
            (parent->childCount - index - 1) * sizeof(TreeNodeFloat *));

    parent->childCount--;
    node->parent = NULL;

    tree->size -= TreeFloat_FreeSubtree(node);

    return true;
}

/* Sucht den ersten Knoten mit diesem Wert per Tiefensuche (iterativ). NULL, wenn nicht gefunden. */
TreeNodeFloat *TreeFloat_Find(const TreeFloat *tree, float value)
{
    if (tree == NULL || tree->root == NULL)
    {
        return NULL;
    }

    size_t capacity = 16;
    size_t top = 0;
    TreeNodeFloat **stack = malloc(capacity * sizeof(TreeNodeFloat *));
    TreeNodeFloat *found = NULL;

    if (stack == NULL)
    {
        return NULL;
    }

    stack[top++] = tree->root;

    while (top > 0)
    {
        TreeNodeFloat *node = stack[--top];

        if (node->value == value)
        {
            found = node;
            break;
        }

        for (size_t i = node->childCount; i > 0; i--)
        {
            if (top == capacity)
            {
                if (capacity > SIZE_MAX / 2 / sizeof(TreeNodeFloat *))
                {
                    free(stack);
                    return NULL;
                }

                TreeNodeFloat **temp = realloc(stack, capacity * 2 * sizeof(TreeNodeFloat *));

                if (temp == NULL)
                {
                    free(stack);
                    return NULL;
                }

                stack = temp;
                capacity *= 2;
            }

            stack[top++] = node->children[i - 1];
        }
    }

    free(stack);

    return found;
}

/* Gibt den Elternknoten zurueck. */
TreeNodeFloat *TreeFloat_GetParent(const TreeNodeFloat *node)
{
    return node == NULL ? NULL : node->parent;
}

/* Gibt das Kind an Position index zurueck. */
TreeNodeFloat *TreeFloat_GetChild(const TreeNodeFloat *node, size_t index)
{
    if (node == NULL || index >= node->childCount)
    {
        return NULL;
    }

    return node->children[index];
}

/* Gibt die Anzahl der direkten Kinder zurueck. */
size_t TreeFloat_GetChildCount(const TreeNodeFloat *node)
{
    return node == NULL ? 0 : node->childCount;
}

/* Gibt die Gesamtzahl aller Knoten zurueck. */
size_t TreeFloat_GetSize(const TreeFloat *tree)
{
    return tree == NULL ? 0 : tree->size;
}

/* true, wenn der Baum leer ist (auch bei NULL). */
bool TreeFloat_IsEmpty(const TreeFloat *tree)
{
    return tree == NULL || tree->root == NULL;
}

/* true, wenn node keinen Elternknoten hat. */
bool TreeFloat_IsRoot(const TreeNodeFloat *node)
{
    return node != NULL && node->parent == NULL;
}

/* true, wenn node keine Kinder hat. */
bool TreeFloat_IsLeaf(const TreeNodeFloat *node)
{
    return node != NULL && node->childCount == 0;
}

/* Entfernt alle Knoten. */
void TreeFloat_Clear(TreeFloat *tree)
{
    if (tree == NULL)
    {
        return;
    }

    if (tree->root != NULL)
    {
        TreeFloat_FreeSubtree(tree->root);
    }

    tree->root = NULL;
    tree->size = 0;
}

/* Gibt den ganzen Baum frei (wie Clear). */
void TreeFloat_Free(TreeFloat *tree)
{
    TreeFloat_Clear(tree);
}

/* =========================================================
   FLAT TREE
   ========================================================= */

/* Interner Helfer: prueft, ob index ein gueltiger Knotenindex ist. */
static bool FlatTreeFloat_IsValidIndex(const FlatTreeFloat *tree, ptrdiff_t index)
{
    return tree != NULL && tree->nodes != NULL &&
           index >= 0 && (size_t)index < tree->size;
}

/* Interner Helfer: haengt den Knoten aus der Kinderliste seines Elternknotens aus. */
static void FlatTreeFloat_Unlink(FlatTreeFloat *tree, ptrdiff_t index)
{
    FlatTreeNodeFloat *node = &tree->nodes[index];
    FlatTreeNodeFloat *parent = &tree->nodes[node->parentIndex];
    ptrdiff_t next = node->nextSiblingIndex;

    if (parent->firstChildIndex == index)
    {
        parent->firstChildIndex = next;

        if (parent->lastChildIndex == index)
        {
            parent->lastChildIndex = FLATTREE_NONE;
        }
    }
    else
    {
        ptrdiff_t previous = parent->firstChildIndex;

        while (tree->nodes[previous].nextSiblingIndex != index)
        {
            previous = tree->nodes[previous].nextSiblingIndex;
        }

        tree->nodes[previous].nextSiblingIndex = next;

        if (parent->lastChildIndex == index)
        {
            parent->lastChildIndex = previous;
        }
    }
}

/* Initialisiert einen leeren Baum. */
void FlatTreeFloat_Init(FlatTreeFloat *tree)
{
    if (tree == NULL)
    {
        return;
    }

    tree->nodes = NULL;
    tree->size = 0;
    tree->capacity = 0;
    tree->rootIndex = FLATTREE_NONE;
}

/* Fuegt einen Knoten ein und gibt seinen Index zurueck (-1 bei Fehler). */
ptrdiff_t FlatTreeFloat_AddNode(FlatTreeFloat *tree, ptrdiff_t parentIndex, float value)
{
    if (tree == NULL)
    {
        return -1;
    }

    if (parentIndex == FLATTREE_NONE)
    {
        if (tree->rootIndex != FLATTREE_NONE)
        {
            return -1;
        }
    }
    else if (!FlatTreeFloat_IsValidIndex(tree, parentIndex))
    {
        return -1;
    }

    if (tree->size == tree->capacity)
    {
        void *temp = ds_grow(tree->nodes, &tree->capacity, DS_GROWTH_DOUBLE, sizeof(FlatTreeNodeFloat));

        if (temp == NULL)
        {
            return -1;
        }

        tree->nodes = temp;
    }

    if (tree->size > (size_t)PTRDIFF_MAX)
    {
        return -1;
    }

    ptrdiff_t newIndex = (ptrdiff_t)tree->size;
    FlatTreeNodeFloat *node = &tree->nodes[newIndex];

    node->value = value;
    node->parentIndex = parentIndex;
    node->firstChildIndex = FLATTREE_NONE;
    node->lastChildIndex = FLATTREE_NONE;
    node->nextSiblingIndex = FLATTREE_NONE;

    if (parentIndex == FLATTREE_NONE)
    {
        tree->rootIndex = newIndex;
    }
    else
    {
        FlatTreeNodeFloat *parent = &tree->nodes[parentIndex];

        if (parent->firstChildIndex == FLATTREE_NONE)
        {
            parent->firstChildIndex = newIndex;
        }
        else
        {
            tree->nodes[parent->lastChildIndex].nextSiblingIndex = newIndex;
        }

        parent->lastChildIndex = newIndex;
    }

    tree->size++;

    return newIndex;
}

/* Entfernt den Knoten samt Unterbaum und komprimiert das Array (Indizes koennen sich aendern).
   Kinder haben immer einen groesseren Index als ihr Elternknoten, das nutzt die Markierung. */
bool FlatTreeFloat_Remove(FlatTreeFloat *tree, ptrdiff_t index)
{
    if (!FlatTreeFloat_IsValidIndex(tree, index))
    {
        return false;
    }

    if (index == tree->rootIndex)
    {
        FlatTreeFloat_Clear(tree);
        return true;
    }

    size_t oldSize = tree->size;

    if (oldSize > SIZE_MAX / sizeof(ptrdiff_t))
    {
        return false;
    }

    /* map[i] == -1: Knoten wird entfernt, sonst spaeter der neue Index. */
    ptrdiff_t *map = calloc(oldSize, sizeof(ptrdiff_t));

    if (map == NULL)
    {
        return false;
    }

    FlatTreeFloat_Unlink(tree, index);

    map[index] = -1;

    for (size_t i = (size_t)index + 1; i < oldSize; i++)
    {
        ptrdiff_t parent = tree->nodes[i].parentIndex;

        if (parent != FLATTREE_NONE && map[parent] == -1)
        {
            map[i] = -1;
        }
    }

    size_t newSize = 0;

    for (size_t i = 0; i < oldSize; i++)
    {
        if (map[i] != -1)
        {
            map[i] = (ptrdiff_t)newSize;
            newSize++;
        }
    }

    for (size_t i = 0; i < oldSize; i++)
    {
        if (map[i] != -1)
        {
            tree->nodes[map[i]] = tree->nodes[i];
        }
    }

    for (size_t i = 0; i < newSize; i++)
    {
        FlatTreeNodeFloat *node = &tree->nodes[i];

        if (node->parentIndex != FLATTREE_NONE)
        {
            node->parentIndex = map[node->parentIndex];
        }

        if (node->firstChildIndex != FLATTREE_NONE)
        {
            node->firstChildIndex = map[node->firstChildIndex];
        }

        if (node->lastChildIndex != FLATTREE_NONE)
        {
            node->lastChildIndex = map[node->lastChildIndex];
        }

        if (node->nextSiblingIndex != FLATTREE_NONE)
        {
            node->nextSiblingIndex = map[node->nextSiblingIndex];
        }
    }

    tree->rootIndex = map[tree->rootIndex];
    tree->size = newSize;

    free(map);

    return true;
}

/* Sucht den ersten Knoten mit diesem Wert. */
ptrdiff_t FlatTreeFloat_Find(const FlatTreeFloat *tree, float value)
{
    if (tree == NULL || tree->nodes == NULL)
    {
        return -1;
    }

    for (size_t i = 0; i < tree->size; i++)
    {
        if (tree->nodes[i].value == value)
        {
            return (ptrdiff_t)i;
        }
    }

    return -1;
}

/* Gibt den Elternindex zurueck. */
ptrdiff_t FlatTreeFloat_GetParent(const FlatTreeFloat *tree, ptrdiff_t index)
{
    return FlatTreeFloat_IsValidIndex(tree, index) ? tree->nodes[index].parentIndex : -1;
}

/* Gibt den Index des ersten Kindes zurueck. */
ptrdiff_t FlatTreeFloat_GetFirstChild(const FlatTreeFloat *tree, ptrdiff_t index)
{
    return FlatTreeFloat_IsValidIndex(tree, index) ? tree->nodes[index].firstChildIndex : -1;
}

/* Gibt den Index des naechsten Geschwisters zurueck. */
ptrdiff_t FlatTreeFloat_GetNextSibling(const FlatTreeFloat *tree, ptrdiff_t index)
{
    return FlatTreeFloat_IsValidIndex(tree, index) ? tree->nodes[index].nextSiblingIndex : -1;
}

/* Zaehlt die direkten Kinder. */
ptrdiff_t FlatTreeFloat_GetChildCount(const FlatTreeFloat *tree, ptrdiff_t index)
{
    if (!FlatTreeFloat_IsValidIndex(tree, index))
    {
        return -1;
    }

    ptrdiff_t count = 0;
    ptrdiff_t child = tree->nodes[index].firstChildIndex;

    while (child != FLATTREE_NONE)
    {
        count++;
        child = tree->nodes[child].nextSiblingIndex;
    }

    return count;
}

/* Gibt die Anzahl aller Knoten zurueck. */
size_t FlatTreeFloat_GetSize(const FlatTreeFloat *tree)
{
    return tree == NULL ? 0 : tree->size;
}

/* true, wenn der Baum leer ist (auch bei NULL). */
bool FlatTreeFloat_IsEmpty(const FlatTreeFloat *tree)
{
    return tree == NULL || tree->size == 0;
}

/* true, wenn index die Wurzel ist. */
bool FlatTreeFloat_IsRoot(const FlatTreeFloat *tree, ptrdiff_t index)
{
    return FlatTreeFloat_IsValidIndex(tree, index) && index == tree->rootIndex;
}

/* true, wenn der Knoten keine Kinder hat. */
bool FlatTreeFloat_IsLeaf(const FlatTreeFloat *tree, ptrdiff_t index)
{
    return FlatTreeFloat_IsValidIndex(tree, index) &&
           tree->nodes[index].firstChildIndex == FLATTREE_NONE;
}

/* Entfernt alle Knoten, der Speicher bleibt erhalten. */
void FlatTreeFloat_Clear(FlatTreeFloat *tree)
{
    if (tree == NULL)
    {
        return;
    }

    tree->size = 0;
    tree->rootIndex = FLATTREE_NONE;
}

/* Gibt den Speicher frei. */
void FlatTreeFloat_Free(FlatTreeFloat *tree)
{
    if (tree == NULL)
    {
        return;
    }

    free(tree->nodes);

    tree->nodes = NULL;
    tree->size = 0;
    tree->capacity = 0;
    tree->rootIndex = FLATTREE_NONE;
}

/* =========================================================
   BINARY TREE
   ========================================================= */

/* Interner Helfer: zaehlt die Knoten eines Unterbaums. */
static size_t BinaryTreeFloat_CountNodes(const BinaryTreeNodeFloat *node)
{
    if (node == NULL)
    {
        return 0;
    }

    return 1 + BinaryTreeFloat_CountNodes(node->left) + BinaryTreeFloat_CountNodes(node->right);
}

/* Interner Helfer: berechnet die Hoehe eines Unterbaums. */
static size_t BinaryTreeFloat_NodeHeight(const BinaryTreeNodeFloat *node)
{
    if (node == NULL)
    {
        return 0;
    }

    size_t left = BinaryTreeFloat_NodeHeight(node->left);
    size_t right = BinaryTreeFloat_NodeHeight(node->right);

    return (left > right ? left : right) + 1;
}

/* Interner Helfer: sucht einen Wert in einem Unterbaum. */
static bool BinaryTreeFloat_ContainsValue(const BinaryTreeNodeFloat *node, float value)
{
    if (node == NULL)
    {
        return false;
    }

    return node->value == value ||
           BinaryTreeFloat_ContainsValue(node->left, value) ||
           BinaryTreeFloat_ContainsValue(node->right, value);
}

/* Interner Helfer: true, wenn node zu diesem Baum gehoert (Weg nach oben, O(Tiefe)). */
static bool BinaryTreeFloat_Belongs(const BinaryTreeFloat *tree, const BinaryTreeNodeFloat *node)
{
    if (tree == NULL || tree->root == NULL || node == NULL)
    {
        return false;
    }

    while (node->parent != NULL)
    {
        node = node->parent;
    }

    return node == tree->root;
}

/* Interner Helfer: besucht Wurzel, links, rechts. */
static void BinaryTreeFloat_WalkPreorder(const BinaryTreeNodeFloat *node,
                                    BinaryTreeVisitFnFloat visit,
                                    void *context)
{
    if (node == NULL)
    {
        return;
    }

    visit(node->value, context);
    BinaryTreeFloat_WalkPreorder(node->left, visit, context);
    BinaryTreeFloat_WalkPreorder(node->right, visit, context);
}

/* Interner Helfer: besucht links, Wurzel, rechts. */
static void BinaryTreeFloat_WalkInorder(const BinaryTreeNodeFloat *node,
                                   BinaryTreeVisitFnFloat visit,
                                   void *context)
{
    if (node == NULL)
    {
        return;
    }

    BinaryTreeFloat_WalkInorder(node->left, visit, context);
    visit(node->value, context);
    BinaryTreeFloat_WalkInorder(node->right, visit, context);
}

/* Interner Helfer: besucht links, rechts, Wurzel. */
static void BinaryTreeFloat_WalkPostorder(const BinaryTreeNodeFloat *node,
                                     BinaryTreeVisitFnFloat visit,
                                     void *context)
{
    if (node == NULL)
    {
        return;
    }

    BinaryTreeFloat_WalkPostorder(node->left, visit, context);
    BinaryTreeFloat_WalkPostorder(node->right, visit, context);
    visit(node->value, context);
}

/* Initialisiert einen leeren Baum. */
bool BinaryTreeFloat_Init(BinaryTreeFloat *tree)
{
    if (tree == NULL)
    {
        return false;
    }

    tree->root = NULL;
    tree->size = 0;

    return true;
}

/* Erzeugt einen einzelnen, unverbundenen Knoten. */
BinaryTreeNodeFloat *BinaryTreeFloat_CreateNode(float value)
{
    BinaryTreeNodeFloat *node = malloc(sizeof(BinaryTreeNodeFloat));

    if (node == NULL)
    {
        return NULL;
    }

    node->value = value;
    node->parent = NULL;
    node->left = NULL;
    node->right = NULL;

    return node;
}

/* Setzt node als Wurzel des leeren Baums. */
bool BinaryTreeFloat_SetRoot(BinaryTreeFloat *tree, BinaryTreeNodeFloat *node)
{
    if (tree == NULL || node == NULL || tree->root != NULL || node->parent != NULL)
    {
        return false;
    }

    tree->root = node;
    tree->size = BinaryTreeFloat_CountNodes(node);

    return true;
}

/* Interner Helfer: gemeinsame Pruefungen fuer SetLeft und SetRight. */
static bool BinaryTreeFloat_CanAttach(const BinaryTreeFloat *tree,
                                 const BinaryTreeNodeFloat *parent,
                                 const BinaryTreeNodeFloat *child,
                                 size_t *count)
{
    if (tree == NULL || parent == NULL || child == NULL)
    {
        return false;
    }

    /* child muss frei sein und darf nicht schon die Wurzel sein (das waere ein Zyklus). */
    if (child->parent != NULL || child == tree->root)
    {
        return false;
    }

    if (!BinaryTreeFloat_Belongs(tree, parent))
    {
        return false;
    }

    *count = BinaryTreeFloat_CountNodes(child);

    return *count <= SIZE_MAX - tree->size;
}

/* Haengt child als linkes Kind an parent. */
bool BinaryTreeFloat_SetLeft(BinaryTreeFloat *tree, BinaryTreeNodeFloat *parent, BinaryTreeNodeFloat *child)
{
    size_t count;

    if (!BinaryTreeFloat_CanAttach(tree, parent, child, &count) || parent->left != NULL)
    {
        return false;
    }

    parent->left = child;
    child->parent = parent;
    tree->size += count;

    return true;
}

/* Haengt child als rechtes Kind an parent. */
bool BinaryTreeFloat_SetRight(BinaryTreeFloat *tree, BinaryTreeNodeFloat *parent, BinaryTreeNodeFloat *child)
{
    size_t count;

    if (!BinaryTreeFloat_CanAttach(tree, parent, child, &count) || parent->right != NULL)
    {
        return false;
    }

    parent->right = child;
    child->parent = parent;
    tree->size += count;

    return true;
}

/* Gibt das linke Kind zurueck. */
BinaryTreeNodeFloat *BinaryTreeFloat_GetLeft(const BinaryTreeNodeFloat *node)
{
    return node == NULL ? NULL : node->left;
}

/* Gibt das rechte Kind zurueck. */
BinaryTreeNodeFloat *BinaryTreeFloat_GetRight(const BinaryTreeNodeFloat *node)
{
    return node == NULL ? NULL : node->right;
}

/* true, wenn der Wert irgendwo im Baum vorkommt. */
bool BinaryTreeFloat_Contains(const BinaryTreeFloat *tree, float value)
{
    return tree != NULL && BinaryTreeFloat_ContainsValue(tree->root, value);
}

/* Gibt die Anzahl aller Knoten zurueck. */
size_t BinaryTreeFloat_Count(const BinaryTreeFloat *tree)
{
    return tree == NULL ? 0 : tree->size;
}

/* Gibt die Hoehe des Baums zurueck. */
size_t BinaryTreeFloat_Height(const BinaryTreeFloat *tree)
{
    return tree == NULL ? 0 : BinaryTreeFloat_NodeHeight(tree->root);
}

/* true, wenn der Baum leer ist (auch bei NULL). */
bool BinaryTreeFloat_IsEmpty(const BinaryTreeFloat *tree)
{
    return tree == NULL || tree->root == NULL;
}

/* Besucht alle Werte: Wurzel, links, rechts. */
void BinaryTreeFloat_Preorder(const BinaryTreeFloat *tree, BinaryTreeVisitFnFloat visit, void *context)
{
    if (tree != NULL && visit != NULL)
    {
        BinaryTreeFloat_WalkPreorder(tree->root, visit, context);
    }
}

/* Besucht alle Werte: links, Wurzel, rechts. */
void BinaryTreeFloat_Inorder(const BinaryTreeFloat *tree, BinaryTreeVisitFnFloat visit, void *context)
{
    if (tree != NULL && visit != NULL)
    {
        BinaryTreeFloat_WalkInorder(tree->root, visit, context);
    }
}

/* Besucht alle Werte: links, rechts, Wurzel. */
void BinaryTreeFloat_Postorder(const BinaryTreeFloat *tree, BinaryTreeVisitFnFloat visit, void *context)
{
    if (tree != NULL && visit != NULL)
    {
        BinaryTreeFloat_WalkPostorder(tree->root, visit, context);
    }
}

/* Gibt alle Knoten iterativ frei (kein Stack-Ueberlauf bei sehr tiefen Baeumen). */
void BinaryTreeFloat_Clear(BinaryTreeFloat *tree)
{
    if (tree == NULL)
    {
        return;
    }

    BinaryTreeNodeFloat *current = tree->root;

    while (current != NULL)
    {
        if (current->left != NULL)
        {
            current = current->left;
        }
        else if (current->right != NULL)
        {
            current = current->right;
        }
        else
        {
            BinaryTreeNodeFloat *parent = current->parent;

            if (parent != NULL)
            {
                if (parent->left == current)
                {
                    parent->left = NULL;
                }
                else
                {
                    parent->right = NULL;
                }
            }

            free(current);

            current = parent;
        }
    }

    tree->root = NULL;
    tree->size = 0;
}

/* Gibt den ganzen Baum frei (wie Clear). */
void BinaryTreeFloat_Free(BinaryTreeFloat *tree)
{
    BinaryTreeFloat_Clear(tree);
}

/* ======================================================================
   Datentyp double  (Namensendung "Double")
   ====================================================================== */

/* =========================================================
   DYNAMIC ARRAY
   ========================================================= */

/* Initialisiert das Array; bei Fehler bleibt es in einem gueltigen, leeren Zustand. */
bool DynamicArrayDouble_Init(DynamicArrayDouble *array, size_t capacity, DsGrowth growth)
{
    if (array == NULL)
    {
        return false;
    }

    array->data = NULL;
    array->count = 0;
    array->capacity = 0;
    array->growth = DS_GROWTH_DOUBLE;

    if (!ds_growth_valid(growth))
    {
        return false;
    }

    bool ok;
    array->data = ds_alloc(capacity, sizeof(double), &ok);

    if (!ok)
    {
        return false;
    }

    array->capacity = capacity;
    array->growth = growth;

    return true;
}

/* Interner Helfer: sorgt dafuer, dass mindestens ein Platz frei ist. */
static bool DynamicArrayDouble_EnsureSpace(DynamicArrayDouble *array)
{
    if (array->count < array->capacity)
    {
        return true;
    }

    void *temp = ds_grow(array->data, &array->capacity, array->growth, sizeof(double));

    if (temp == NULL)
    {
        return false;
    }

    array->data = temp;

    return true;
}

/* Haengt value am Ende an. */
bool DynamicArrayDouble_Push(DynamicArrayDouble *array, double value)
{
    if (array == NULL || !DynamicArrayDouble_EnsureSpace(array))
    {
        return false;
    }

    array->data[array->count] = value;
    array->count++;

    return true;
}

/* Entfernt das letzte Element und liefert es in *value. */
bool DynamicArrayDouble_Pop(DynamicArrayDouble *array, double *value)
{
    if (array == NULL || value == NULL || array->count == 0)
    {
        return false;
    }

    array->count--;
    *value = array->data[array->count];

    return true;
}

/* Fuegt value an Position index ein und verschiebt die Folgeelemente. */
bool DynamicArrayDouble_Insert(DynamicArrayDouble *array, size_t index, double value)
{
    if (array == NULL || index > array->count || !DynamicArrayDouble_EnsureSpace(array))
    {
        return false;
    }

    if (index < array->count)
    {
        memmove(&array->data[index + 1],
                &array->data[index],
                (array->count - index) * sizeof(double));
    }

    array->data[index] = value;
    array->count++;

    return true;
}

/* Entfernt das Element an Position index und schliesst die Luecke. */
bool DynamicArrayDouble_Remove(DynamicArrayDouble *array, size_t index)
{
    if (array == NULL || index >= array->count)
    {
        return false;
    }

    memmove(&array->data[index],
            &array->data[index + 1],
            (array->count - index - 1) * sizeof(double));

    array->count--;

    return true;
}

/* Liest das Element an Position index. */
bool DynamicArrayDouble_Get(const DynamicArrayDouble *array, size_t index, double *value)
{
    if (array == NULL || value == NULL || index >= array->count)
    {
        return false;
    }

    *value = array->data[index];

    return true;
}

/* Ueberschreibt das Element an Position index. */
bool DynamicArrayDouble_Set(DynamicArrayDouble *array, size_t index, double value)
{
    if (array == NULL || index >= array->count)
    {
        return false;
    }

    array->data[index] = value;

    return true;
}

/* Gibt die Anzahl der Elemente zurueck. */
size_t DynamicArrayDouble_GetCount(const DynamicArrayDouble *array)
{
    return array == NULL ? 0 : array->count;
}

/* Gibt die Kapazitaet zurueck. */
size_t DynamicArrayDouble_GetCapacity(const DynamicArrayDouble *array)
{
    return array == NULL ? 0 : array->capacity;
}

/* Setzt die Elementanzahl auf 0, der Speicher bleibt erhalten. */
void DynamicArrayDouble_Clear(DynamicArrayDouble *array)
{
    if (array != NULL)
    {
        array->count = 0;
    }
}

/* Gibt den Speicher frei und setzt die Struktur zurueck. */
void DynamicArrayDouble_Free(DynamicArrayDouble *array)
{
    if (array == NULL)
    {
        return;
    }

    free(array->data);

    array->data = NULL;
    array->count = 0;
    array->capacity = 0;
}

/* =========================================================
   LINKED LIST
   ========================================================= */

/* Interner Helfer: legt einen neuen Knoten an. */
static LinkedListNodeDouble *LinkedListDouble_NewNode(double value)
{
    LinkedListNodeDouble *node = malloc(sizeof(LinkedListNodeDouble));

    if (node == NULL)
    {
        return NULL;
    }

    node->value = value;
    node->next = NULL;

    return node;
}

/* Interner Helfer: liefert den Knoten an Position index (index muss gueltig sein). */
static LinkedListNodeDouble *LinkedListDouble_NodeAt(const LinkedListDouble *list, size_t index)
{
    LinkedListNodeDouble *current = list->head;

    for (size_t i = 0; i < index; i++)
    {
        current = current->next;
    }

    return current;
}

/* Initialisiert eine leere Liste. */
void LinkedListDouble_Init(LinkedListDouble *list)
{
    if (list == NULL)
    {
        return;
    }

    list->head = NULL;
    list->tail = NULL;
    list->size = 0;
}

/* Fuegt value vorn ein. */
bool LinkedListDouble_PushFront(LinkedListDouble *list, double value)
{
    if (list == NULL)
    {
        return false;
    }

    LinkedListNodeDouble *node = LinkedListDouble_NewNode(value);

    if (node == NULL)
    {
        return false;
    }

    node->next = list->head;
    list->head = node;

    if (list->tail == NULL)
    {
        list->tail = node;
    }

    list->size++;

    return true;
}

/* Fuegt value hinten ein (ueber den tail-Zeiger in O(1)). */
bool LinkedListDouble_PushBack(LinkedListDouble *list, double value)
{
    if (list == NULL)
    {
        return false;
    }

    LinkedListNodeDouble *node = LinkedListDouble_NewNode(value);

    if (node == NULL)
    {
        return false;
    }

    if (list->tail == NULL)
    {
        list->head = node;
    }
    else
    {
        list->tail->next = node;
    }

    list->tail = node;
    list->size++;

    return true;
}

/* Fuegt value an Position index ein. */
bool LinkedListDouble_Insert(LinkedListDouble *list, size_t index, double value)
{
    if (list == NULL || index > list->size)
    {
        return false;
    }

    if (index == 0)
    {
        return LinkedListDouble_PushFront(list, value);
    }

    if (index == list->size)
    {
        return LinkedListDouble_PushBack(list, value);
    }

    LinkedListNodeDouble *node = LinkedListDouble_NewNode(value);

    if (node == NULL)
    {
        return false;
    }

    LinkedListNodeDouble *previous = LinkedListDouble_NodeAt(list, index - 1);

    node->next = previous->next;
    previous->next = node;
    list->size++;

    return true;
}

/* Entfernt das Element an Position index und pflegt head und tail. */
bool LinkedListDouble_Remove(LinkedListDouble *list, size_t index)
{
    if (list == NULL || index >= list->size)
    {
        return false;
    }

    LinkedListNodeDouble *removed;

    if (index == 0)
    {
        removed = list->head;
        list->head = removed->next;

        if (list->head == NULL)
        {
            list->tail = NULL;
        }
    }
    else
    {
        LinkedListNodeDouble *previous = LinkedListDouble_NodeAt(list, index - 1);

        removed = previous->next;
        previous->next = removed->next;

        if (removed == list->tail)
        {
            list->tail = previous;
        }
    }

    free(removed);
    list->size--;

    return true;
}

/* Liest das Element an Position index. */
bool LinkedListDouble_Get(const LinkedListDouble *list, size_t index, double *value)
{
    if (list == NULL || value == NULL || index >= list->size)
    {
        return false;
    }

    *value = LinkedListDouble_NodeAt(list, index)->value;

    return true;
}

/* Ueberschreibt das Element an Position index. */
bool LinkedListDouble_Set(LinkedListDouble *list, size_t index, double value)
{
    if (list == NULL || index >= list->size)
    {
        return false;
    }

    LinkedListDouble_NodeAt(list, index)->value = value;

    return true;
}

/* Sucht den Wert und gibt seinen Index zurueck, sonst -1. */
ptrdiff_t LinkedListDouble_IndexOf(const LinkedListDouble *list, double value)
{
    if (list == NULL)
    {
        return -1;
    }

    const LinkedListNodeDouble *current = list->head;
    ptrdiff_t index = 0;

    while (current != NULL)
    {
        if (current->value == value)
        {
            return index;
        }

        current = current->next;
        index++;
    }

    return -1;
}

/* true, wenn der Wert vorkommt. */
bool LinkedListDouble_Contains(const LinkedListDouble *list, double value)
{
    return LinkedListDouble_IndexOf(list, value) != -1;
}

/* Gibt die Anzahl der Elemente zurueck. */
size_t LinkedListDouble_GetCount(const LinkedListDouble *list)
{
    return list == NULL ? 0 : list->size;
}

/* Gibt alle Knoten frei. */
void LinkedListDouble_Clear(LinkedListDouble *list)
{
    if (list == NULL)
    {
        return;
    }

    LinkedListNodeDouble *current = list->head;

    while (current != NULL)
    {
        LinkedListNodeDouble *next = current->next;

        free(current);

        current = next;
    }

    list->head = NULL;
    list->tail = NULL;
    list->size = 0;
}

/* Gibt alle Knoten frei (wie Clear). */
void LinkedListDouble_Free(LinkedListDouble *list)
{
    LinkedListDouble_Clear(list);
}

/* =========================================================
   STACK
   ========================================================= */

/* Initialisiert den Stack; bei Fehler bleibt er in einem gueltigen, leeren Zustand. */
bool StackDouble_Init(StackDouble *stack, size_t capacity, DsGrowth growth)
{
    if (stack == NULL)
    {
        return false;
    }

    stack->data = NULL;
    stack->count = 0;
    stack->capacity = 0;
    stack->growth = DS_GROWTH_DOUBLE;

    if (!ds_growth_valid(growth))
    {
        return false;
    }

    bool ok;
    stack->data = ds_alloc(capacity, sizeof(double), &ok);

    if (!ok)
    {
        return false;
    }

    stack->capacity = capacity;
    stack->growth = growth;

    return true;
}

/* Legt value oben auf den Stack und waechst bei Bedarf. */
bool StackDouble_Push(StackDouble *stack, double value)
{
    if (stack == NULL)
    {
        return false;
    }

    if (stack->count == stack->capacity)
    {
        void *temp = ds_grow(stack->data, &stack->capacity, stack->growth, sizeof(double));

        if (temp == NULL)
        {
            return false;
        }

        stack->data = temp;
    }

    stack->data[stack->count] = value;
    stack->count++;

    return true;
}

/* Nimmt das oberste Element herunter. */
bool StackDouble_Pop(StackDouble *stack, double *value)
{
    if (stack == NULL || value == NULL || stack->count == 0)
    {
        return false;
    }

    stack->count--;
    *value = stack->data[stack->count];

    return true;
}

/* Liest das oberste Element ohne Entfernen. */
bool StackDouble_Peek(const StackDouble *stack, double *value)
{
    if (stack == NULL || value == NULL || stack->count == 0)
    {
        return false;
    }

    *value = stack->data[stack->count - 1];

    return true;
}

/* true, wenn der Stack leer ist (auch bei NULL). */
bool StackDouble_IsEmpty(const StackDouble *stack)
{
    return stack == NULL || stack->count == 0;
}

/* Gibt die Anzahl der Elemente zurueck. */
size_t StackDouble_GetCount(const StackDouble *stack)
{
    return stack == NULL ? 0 : stack->count;
}

/* Leert den Stack, der Speicher bleibt erhalten. */
void StackDouble_Clear(StackDouble *stack)
{
    if (stack != NULL)
    {
        stack->count = 0;
    }
}

/* Gibt den Speicher frei. */
void StackDouble_Free(StackDouble *stack)
{
    if (stack == NULL)
    {
        return;
    }

    free(stack->data);

    stack->data = NULL;
    stack->count = 0;
    stack->capacity = 0;
}

/* =========================================================
   QUEUE
   ========================================================= */

/* Initialisiert die Queue; bei Fehler bleibt sie in einem gueltigen, leeren Zustand. */
bool QueueDouble_Init(QueueDouble *queue, size_t capacity, DsGrowth growth)
{
    if (queue == NULL)
    {
        return false;
    }

    queue->data = NULL;
    queue->front = 0;
    queue->rear = 0;
    queue->count = 0;
    queue->capacity = 0;
    queue->growth = DS_GROWTH_DOUBLE;

    if (!ds_growth_valid(growth))
    {
        return false;
    }

    bool ok;
    queue->data = ds_alloc(capacity, sizeof(double), &ok);

    if (!ok)
    {
        return false;
    }

    queue->capacity = capacity;
    queue->growth = growth;

    return true;
}

/* Interner Helfer: vergroessert den Ringpuffer, wenn er voll ist, und ordnet die Elemente neu. */
static bool QueueDouble_EnsureSpace(QueueDouble *queue)
{
    if (queue->count < queue->capacity)
    {
        return true;
    }

    size_t newCapacity;

    if (!ds_next_capacity(queue->capacity, queue->growth, sizeof(double), &newCapacity))
    {
        return false;
    }

    double *newData = malloc(newCapacity * sizeof(double));

    if (newData == NULL)
    {
        return false;
    }

    for (size_t i = 0; i < queue->count; i++)
    {
        newData[i] = queue->data[(queue->front + i) % queue->capacity];
    }

    free(queue->data);

    queue->data = newData;
    queue->capacity = newCapacity;
    queue->front = 0;
    queue->rear = queue->count;

    return true;
}

/* Haengt value hinten an. */
bool QueueDouble_Enqueue(QueueDouble *queue, double value)
{
    if (queue == NULL || !QueueDouble_EnsureSpace(queue))
    {
        return false;
    }

    queue->data[queue->rear] = value;
    queue->rear = (queue->rear + 1) % queue->capacity;
    queue->count++;

    return true;
}

/* Entfernt das vorderste Element. */
bool QueueDouble_Dequeue(QueueDouble *queue, double *value)
{
    if (queue == NULL || value == NULL || queue->count == 0)
    {
        return false;
    }

    *value = queue->data[queue->front];
    queue->front = (queue->front + 1) % queue->capacity;
    queue->count--;

    return true;
}

/* Liest das vorderste Element ohne Entfernen. */
bool QueueDouble_Peek(const QueueDouble *queue, double *value)
{
    if (queue == NULL || value == NULL || queue->count == 0)
    {
        return false;
    }

    *value = queue->data[queue->front];

    return true;
}

/* true, wenn die Queue leer ist (auch bei NULL). */
bool QueueDouble_IsEmpty(const QueueDouble *queue)
{
    return queue == NULL || queue->count == 0;
}

/* Gibt die Anzahl der Elemente zurueck. */
size_t QueueDouble_GetCount(const QueueDouble *queue)
{
    return queue == NULL ? 0 : queue->count;
}

/* Leert die Queue, der Speicher bleibt erhalten. */
void QueueDouble_Clear(QueueDouble *queue)
{
    if (queue == NULL)
    {
        return;
    }

    queue->front = 0;
    queue->rear = 0;
    queue->count = 0;
}

/* Gibt den Speicher frei. */
void QueueDouble_Free(QueueDouble *queue)
{
    if (queue == NULL)
    {
        return;
    }

    free(queue->data);

    queue->data = NULL;
    queue->front = 0;
    queue->rear = 0;
    queue->count = 0;
    queue->capacity = 0;
}

/* =========================================================
   HEAP
   ========================================================= */

/* Interner Helfer: true, wenn a im aktuellen Modus vor b stehen muss. */
static bool HeapDouble_HasHigherPriority(const HeapDouble *heap, double a, double b)
{
    return heap->mode == HEAP_MIN ? a < b : a > b;
}

/* Initialisiert den Heap; bei Fehler bleibt er in einem gueltigen, leeren Zustand. */
bool HeapDouble_Init(HeapDouble *heap, size_t capacity, HeapMode mode, DsGrowth growth)
{
    if (heap == NULL)
    {
        return false;
    }

    heap->data = NULL;
    heap->size = 0;
    heap->capacity = 0;
    heap->mode = HEAP_MAX;
    heap->growth = DS_GROWTH_DOUBLE;

    if (!ds_growth_valid(growth) || (mode != HEAP_MIN && mode != HEAP_MAX))
    {
        return false;
    }

    bool ok;
    heap->data = ds_alloc(capacity, sizeof(double), &ok);

    if (!ok)
    {
        return false;
    }

    heap->capacity = capacity;
    heap->mode = mode;
    heap->growth = growth;

    return true;
}

/* Fuegt value ein und schiebt es nach oben, bis die Heap-Eigenschaft gilt. */
bool HeapDouble_Push(HeapDouble *heap, double value)
{
    if (heap == NULL)
    {
        return false;
    }

    if (heap->size == heap->capacity)
    {
        void *temp = ds_grow(heap->data, &heap->capacity, heap->growth, sizeof(double));

        if (temp == NULL)
        {
            return false;
        }

        heap->data = temp;
    }

    size_t index = heap->size;

    heap->data[index] = value;
    heap->size++;

    while (index > 0)
    {
        size_t parent = (index - 1) / 2;

        if (!HeapDouble_HasHigherPriority(heap, heap->data[index], heap->data[parent]))
        {
            break;
        }

        double temp = heap->data[index];
        heap->data[index] = heap->data[parent];
        heap->data[parent] = temp;

        index = parent;
    }

    return true;
}

/* Entfernt das oberste Element und laesst das letzte nach unten sinken. */
bool HeapDouble_Pop(HeapDouble *heap, double *value)
{
    if (heap == NULL || value == NULL || heap->size == 0)
    {
        return false;
    }

    *value = heap->data[0];

    heap->size--;

    if (heap->size == 0)
    {
        return true;
    }

    heap->data[0] = heap->data[heap->size];

    size_t index = 0;

    while (true)
    {
        size_t left = index * 2 + 1;
        size_t right = left + 1;
        size_t best = index;

        if (left < heap->size &&
            HeapDouble_HasHigherPriority(heap, heap->data[left], heap->data[best]))
        {
            best = left;
        }

        if (right < heap->size &&
            HeapDouble_HasHigherPriority(heap, heap->data[right], heap->data[best]))
        {
            best = right;
        }

        if (best == index)
        {
            break;
        }

        double temp = heap->data[index];
        heap->data[index] = heap->data[best];
        heap->data[best] = temp;

        index = best;
    }

    return true;
}

/* Liest das oberste Element ohne Entfernen. */
bool HeapDouble_Peek(const HeapDouble *heap, double *value)
{
    if (heap == NULL || value == NULL || heap->size == 0)
    {
        return false;
    }

    *value = heap->data[0];

    return true;
}

/* true, wenn der Heap leer ist (auch bei NULL). */
bool HeapDouble_IsEmpty(const HeapDouble *heap)
{
    return heap == NULL || heap->size == 0;
}

/* Gibt die Anzahl der Elemente zurueck. */
size_t HeapDouble_GetCount(const HeapDouble *heap)
{
    return heap == NULL ? 0 : heap->size;
}

/* Leert den Heap, der Speicher bleibt erhalten. */
void HeapDouble_Clear(HeapDouble *heap)
{
    if (heap != NULL)
    {
        heap->size = 0;
    }
}

/* Gibt den Speicher frei. */
void HeapDouble_Free(HeapDouble *heap)
{
    if (heap == NULL)
    {
        return;
    }

    free(heap->data);

    heap->data = NULL;
    heap->size = 0;
    heap->capacity = 0;
}

/* =========================================================
   PRIORITY QUEUE
   ========================================================= */

/* Interner Helfer: true, wenn a vor b herauskommen muss (Prioritaet, bei Gleichstand der aeltere). */
static bool PriorityQueueDouble_Before(const PriorityQueueDouble *queue,
                                 const PriorityQueueNodeDouble *a,
                                 const PriorityQueueNodeDouble *b)
{
    if (a->priority != b->priority)
    {
        return queue->mode == HEAP_MIN ? a->priority < b->priority
                                       : a->priority > b->priority;
    }

    return a->order < b->order;
}

/* Interner Helfer: vertauscht zwei Knoten. */
static void PriorityQueueDouble_Swap(PriorityQueueNodeDouble *a, PriorityQueueNodeDouble *b)
{
    PriorityQueueNodeDouble temp = *a;
    *a = *b;
    *b = temp;
}

/* Initialisiert die Queue; bei Fehler bleibt sie in einem gueltigen, leeren Zustand. */
bool PriorityQueueDouble_Init(PriorityQueueDouble *queue, size_t capacity, HeapMode mode, DsGrowth growth)
{
    if (queue == NULL)
    {
        return false;
    }

    queue->data = NULL;
    queue->size = 0;
    queue->capacity = 0;
    queue->nextOrder = 0;
    queue->mode = HEAP_MAX;
    queue->growth = DS_GROWTH_DOUBLE;

    if (!ds_growth_valid(growth) || (mode != HEAP_MIN && mode != HEAP_MAX))
    {
        return false;
    }

    bool ok;
    queue->data = ds_alloc(capacity, sizeof(PriorityQueueNodeDouble), &ok);

    if (!ok)
    {
        return false;
    }

    queue->capacity = capacity;
    queue->mode = mode;
    queue->growth = growth;

    return true;
}

/* Fuegt value mit priority ein und sortiert es per Heap-Schritt nach oben. */
bool PriorityQueueDouble_Enqueue(PriorityQueueDouble *queue, double value, double priority)
{
    if (queue == NULL)
    {
        return false;
    }

    if (queue->size == queue->capacity)
    {
        void *temp = ds_grow(queue->data, &queue->capacity, queue->growth,
                             sizeof(PriorityQueueNodeDouble));

        if (temp == NULL)
        {
            return false;
        }

        queue->data = temp;
    }

    size_t index = queue->size;

    queue->data[index].value = value;
    queue->data[index].priority = priority;
    queue->data[index].order = queue->nextOrder++;
    queue->size++;

    while (index > 0)
    {
        size_t parent = (index - 1) / 2;

        if (!PriorityQueueDouble_Before(queue, &queue->data[index], &queue->data[parent]))
        {
            break;
        }

        PriorityQueueDouble_Swap(&queue->data[index], &queue->data[parent]);

        index = parent;
    }

    return true;
}

/* Entfernt das wichtigste Element und laesst das letzte nach unten sinken. */
bool PriorityQueueDouble_Dequeue(PriorityQueueDouble *queue, double *value, double *priority)
{
    if (queue == NULL || value == NULL || queue->size == 0)
    {
        return false;
    }

    *value = queue->data[0].value;

    if (priority != NULL)
    {
        *priority = queue->data[0].priority;
    }

    queue->size--;

    if (queue->size == 0)
    {
        return true;
    }

    queue->data[0] = queue->data[queue->size];

    size_t index = 0;

    while (true)
    {
        size_t left = index * 2 + 1;
        size_t right = left + 1;
        size_t best = index;

        if (left < queue->size &&
            PriorityQueueDouble_Before(queue, &queue->data[left], &queue->data[best]))
        {
            best = left;
        }

        if (right < queue->size &&
            PriorityQueueDouble_Before(queue, &queue->data[right], &queue->data[best]))
        {
            best = right;
        }

        if (best == index)
        {
            break;
        }

        PriorityQueueDouble_Swap(&queue->data[index], &queue->data[best]);

        index = best;
    }

    return true;
}

/* Liest das wichtigste Element ohne Entfernen. */
bool PriorityQueueDouble_Peek(const PriorityQueueDouble *queue, double *value, double *priority)
{
    if (queue == NULL || value == NULL || queue->size == 0)
    {
        return false;
    }

    *value = queue->data[0].value;

    if (priority != NULL)
    {
        *priority = queue->data[0].priority;
    }

    return true;
}

/* true, wenn die Queue leer ist (auch bei NULL). */
bool PriorityQueueDouble_IsEmpty(const PriorityQueueDouble *queue)
{
    return queue == NULL || queue->size == 0;
}

/* Gibt die Anzahl der Elemente zurueck. */
size_t PriorityQueueDouble_GetCount(const PriorityQueueDouble *queue)
{
    return queue == NULL ? 0 : queue->size;
}

/* Leert die Queue, der Speicher bleibt erhalten. */
void PriorityQueueDouble_Clear(PriorityQueueDouble *queue)
{
    if (queue == NULL)
    {
        return;
    }

    queue->size = 0;
    queue->nextOrder = 0;
}

/* Gibt den Speicher frei. */
void PriorityQueueDouble_Free(PriorityQueueDouble *queue)
{
    if (queue == NULL)
    {
        return;
    }

    free(queue->data);

    queue->data = NULL;
    queue->size = 0;
    queue->capacity = 0;
    queue->nextOrder = 0;
}

/* =========================================================
   DOUBLY LINKED LIST
   ========================================================= */

/* Interner Helfer: liefert den Knoten an Position index und startet vom naeheren Ende. */
static DoublyLinkedListNodeDouble *DoublyLinkedListDouble_NodeAt(const DoublyLinkedListDouble *list, size_t index)
{
    DoublyLinkedListNodeDouble *current;

    if (index < list->size / 2)
    {
        current = list->head;

        for (size_t i = 0; i < index; i++)
        {
            current = current->next;
        }
    }
    else
    {
        current = list->tail;

        for (size_t i = list->size - 1; i > index; i--)
        {
            current = current->prev;
        }
    }

    return current;
}

/* Initialisiert eine leere Liste. */
void DoublyLinkedListDouble_Init(DoublyLinkedListDouble *list)
{
    if (list == NULL)
    {
        return;
    }

    list->head = NULL;
    list->tail = NULL;
    list->size = 0;
}

/* Fuegt value vorn ein. */
bool DoublyLinkedListDouble_PushFront(DoublyLinkedListDouble *list, double value)
{
    if (list == NULL)
    {
        return false;
    }

    DoublyLinkedListNodeDouble *node = malloc(sizeof(DoublyLinkedListNodeDouble));

    if (node == NULL)
    {
        return false;
    }

    node->value = value;
    node->prev = NULL;
    node->next = list->head;

    if (list->head != NULL)
    {
        list->head->prev = node;
    }
    else
    {
        list->tail = node;
    }

    list->head = node;
    list->size++;

    return true;
}

/* Fuegt value hinten ein. */
bool DoublyLinkedListDouble_PushBack(DoublyLinkedListDouble *list, double value)
{
    if (list == NULL)
    {
        return false;
    }

    DoublyLinkedListNodeDouble *node = malloc(sizeof(DoublyLinkedListNodeDouble));

    if (node == NULL)
    {
        return false;
    }

    node->value = value;
    node->prev = list->tail;
    node->next = NULL;

    if (list->tail != NULL)
    {
        list->tail->next = node;
    }
    else
    {
        list->head = node;
    }

    list->tail = node;
    list->size++;

    return true;
}

/* Fuegt value an Position index ein. */
bool DoublyLinkedListDouble_Insert(DoublyLinkedListDouble *list, size_t index, double value)
{
    if (list == NULL || index > list->size)
    {
        return false;
    }

    if (index == 0)
    {
        return DoublyLinkedListDouble_PushFront(list, value);
    }

    if (index == list->size)
    {
        return DoublyLinkedListDouble_PushBack(list, value);
    }

    DoublyLinkedListNodeDouble *node = malloc(sizeof(DoublyLinkedListNodeDouble));

    if (node == NULL)
    {
        return false;
    }

    DoublyLinkedListNodeDouble *current = DoublyLinkedListDouble_NodeAt(list, index);

    node->value = value;
    node->prev = current->prev;
    node->next = current;

    current->prev->next = node;
    current->prev = node;

    list->size++;

    return true;
}

/* Entfernt das Element an Position index. */
bool DoublyLinkedListDouble_Remove(DoublyLinkedListDouble *list, size_t index)
{
    if (list == NULL || index >= list->size)
    {
        return false;
    }

    DoublyLinkedListNodeDouble *current = DoublyLinkedListDouble_NodeAt(list, index);

    if (current->prev != NULL)
    {
        current->prev->next = current->next;
    }
    else
    {
        list->head = current->next;
    }

    if (current->next != NULL)
    {
        current->next->prev = current->prev;
    }
    else
    {
        list->tail = current->prev;
    }

    free(current);
    list->size--;

    return true;
}

/* Ueberschreibt das Element an Position index. */
bool DoublyLinkedListDouble_Set(DoublyLinkedListDouble *list, size_t index, double value)
{
    if (list == NULL || index >= list->size)
    {
        return false;
    }

    DoublyLinkedListDouble_NodeAt(list, index)->value = value;

    return true;
}

/* Liest das Element an Position index. */
bool DoublyLinkedListDouble_Get(const DoublyLinkedListDouble *list, size_t index, double *value)
{
    if (list == NULL || value == NULL || index >= list->size)
    {
        return false;
    }

    *value = DoublyLinkedListDouble_NodeAt(list, index)->value;

    return true;
}

/* Sucht den Wert und gibt seinen Index zurueck, sonst -1. */
ptrdiff_t DoublyLinkedListDouble_IndexOf(const DoublyLinkedListDouble *list, double value)
{
    if (list == NULL)
    {
        return -1;
    }

    const DoublyLinkedListNodeDouble *current = list->head;
    ptrdiff_t index = 0;

    while (current != NULL)
    {
        if (current->value == value)
        {
            return index;
        }

        current = current->next;
        index++;
    }

    return -1;
}

/* true, wenn der Wert vorkommt. */
bool DoublyLinkedListDouble_Contains(const DoublyLinkedListDouble *list, double value)
{
    return DoublyLinkedListDouble_IndexOf(list, value) != -1;
}

/* Gibt die Anzahl der Elemente zurueck. */
size_t DoublyLinkedListDouble_GetCount(const DoublyLinkedListDouble *list)
{
    return list == NULL ? 0 : list->size;
}

/* Gibt alle Knoten frei. */
void DoublyLinkedListDouble_Clear(DoublyLinkedListDouble *list)
{
    if (list == NULL)
    {
        return;
    }

    DoublyLinkedListNodeDouble *current = list->head;

    while (current != NULL)
    {
        DoublyLinkedListNodeDouble *next = current->next;

        free(current);

        current = next;
    }

    list->head = NULL;
    list->tail = NULL;
    list->size = 0;
}

/* Gibt alle Knoten frei (wie Clear). */
void DoublyLinkedListDouble_Free(DoublyLinkedListDouble *list)
{
    DoublyLinkedListDouble_Clear(list);
}

/* =========================================================
   RING BUFFER
   ========================================================= */

/* Initialisiert den Puffer; capacity muss > 0 sein. */
bool RingBufferDouble_Init(RingBufferDouble *buffer, size_t capacity)
{
    if (buffer == NULL)
    {
        return false;
    }

    buffer->data = NULL;
    buffer->head = 0;
    buffer->tail = 0;
    buffer->count = 0;
    buffer->capacity = 0;

    if (capacity == 0)
    {
        return false;
    }

    bool ok;
    buffer->data = ds_alloc(capacity, sizeof(double), &ok);

    if (!ok)
    {
        return false;
    }

    buffer->capacity = capacity;

    return true;
}

/* Schreibt value ans Ende; false, wenn voll. */
bool RingBufferDouble_Write(RingBufferDouble *buffer, double value)
{
    if (buffer == NULL || buffer->data == NULL || buffer->count == buffer->capacity)
    {
        return false;
    }

    buffer->data[buffer->tail] = value;
    buffer->tail = (buffer->tail + 1) % buffer->capacity;
    buffer->count++;

    return true;
}

/* Liest und entfernt das aelteste Element. */
bool RingBufferDouble_Read(RingBufferDouble *buffer, double *value)
{
    if (buffer == NULL || buffer->data == NULL || value == NULL || buffer->count == 0)
    {
        return false;
    }

    *value = buffer->data[buffer->head];
    buffer->head = (buffer->head + 1) % buffer->capacity;
    buffer->count--;

    return true;
}

/* Liest das aelteste Element ohne Entfernen. */
bool RingBufferDouble_Peek(const RingBufferDouble *buffer, double *value)
{
    if (buffer == NULL || buffer->data == NULL || value == NULL || buffer->count == 0)
    {
        return false;
    }

    *value = buffer->data[buffer->head];

    return true;
}

/* true, wenn der Puffer leer ist (auch bei NULL). */
bool RingBufferDouble_IsEmpty(const RingBufferDouble *buffer)
{
    return buffer == NULL || buffer->count == 0;
}

/* true, wenn der Puffer voll ist. */
bool RingBufferDouble_IsFull(const RingBufferDouble *buffer)
{
    return buffer != NULL && buffer->count == buffer->capacity;
}

/* Gibt die Anzahl der Elemente zurueck. */
size_t RingBufferDouble_GetCount(const RingBufferDouble *buffer)
{
    return buffer == NULL ? 0 : buffer->count;
}

/* Gibt die Kapazitaet zurueck. */
size_t RingBufferDouble_GetCapacity(const RingBufferDouble *buffer)
{
    return buffer == NULL ? 0 : buffer->capacity;
}

/* Leert den Puffer. */
void RingBufferDouble_Clear(RingBufferDouble *buffer)
{
    if (buffer == NULL)
    {
        return;
    }

    buffer->head = 0;
    buffer->tail = 0;
    buffer->count = 0;
}

/* Gibt den Speicher frei. */
void RingBufferDouble_Free(RingBufferDouble *buffer)
{
    if (buffer == NULL)
    {
        return;
    }

    free(buffer->data);

    buffer->data = NULL;
    buffer->head = 0;
    buffer->tail = 0;
    buffer->count = 0;
    buffer->capacity = 0;
}

/* =========================================================
   DEQUE
   ========================================================= */

/* Initialisiert die Deque; capacity muss > 0 sein. */
bool DequeDouble_Init(DequeDouble *deque, size_t capacity)
{
    if (deque == NULL)
    {
        return false;
    }

    deque->data = NULL;
    deque->front = 0;
    deque->rear = 0;
    deque->count = 0;
    deque->capacity = 0;

    if (capacity == 0)
    {
        return false;
    }

    bool ok;
    deque->data = ds_alloc(capacity, sizeof(double), &ok);

    if (!ok)
    {
        return false;
    }

    deque->capacity = capacity;

    return true;
}

/* Fuegt value vorn ein; false, wenn voll. */
bool DequeDouble_PushFront(DequeDouble *deque, double value)
{
    if (deque == NULL || deque->data == NULL || deque->count == deque->capacity)
    {
        return false;
    }

    deque->front = (deque->front + deque->capacity - 1) % deque->capacity;
    deque->data[deque->front] = value;
    deque->count++;

    return true;
}

/* Fuegt value hinten ein; false, wenn voll. */
bool DequeDouble_PushBack(DequeDouble *deque, double value)
{
    if (deque == NULL || deque->data == NULL || deque->count == deque->capacity)
    {
        return false;
    }

    deque->data[deque->rear] = value;
    deque->rear = (deque->rear + 1) % deque->capacity;
    deque->count++;

    return true;
}

/* Entfernt das vordere Element. */
bool DequeDouble_PopFront(DequeDouble *deque, double *value)
{
    if (deque == NULL || deque->data == NULL || value == NULL || deque->count == 0)
    {
        return false;
    }

    *value = deque->data[deque->front];
    deque->front = (deque->front + 1) % deque->capacity;
    deque->count--;

    return true;
}

/* Entfernt das hintere Element. */
bool DequeDouble_PopBack(DequeDouble *deque, double *value)
{
    if (deque == NULL || deque->data == NULL || value == NULL || deque->count == 0)
    {
        return false;
    }

    deque->rear = (deque->rear + deque->capacity - 1) % deque->capacity;
    *value = deque->data[deque->rear];
    deque->count--;

    return true;
}

/* Liest das vordere Element ohne Entfernen. */
bool DequeDouble_PeekFront(const DequeDouble *deque, double *value)
{
    if (deque == NULL || deque->data == NULL || value == NULL || deque->count == 0)
    {
        return false;
    }

    *value = deque->data[deque->front];

    return true;
}

/* Liest das hintere Element ohne Entfernen. */
bool DequeDouble_PeekBack(const DequeDouble *deque, double *value)
{
    if (deque == NULL || deque->data == NULL || value == NULL || deque->count == 0)
    {
        return false;
    }

    *value = deque->data[(deque->rear + deque->capacity - 1) % deque->capacity];

    return true;
}

/* true, wenn die Deque leer ist (auch bei NULL). */
bool DequeDouble_IsEmpty(const DequeDouble *deque)
{
    return deque == NULL || deque->count == 0;
}

/* true, wenn die Deque voll ist. */
bool DequeDouble_IsFull(const DequeDouble *deque)
{
    return deque != NULL && deque->count == deque->capacity;
}

/* Gibt die Anzahl der Elemente zurueck. */
size_t DequeDouble_GetCount(const DequeDouble *deque)
{
    return deque == NULL ? 0 : deque->count;
}

/* Leert die Deque. */
void DequeDouble_Clear(DequeDouble *deque)
{
    if (deque == NULL)
    {
        return;
    }

    deque->front = 0;
    deque->rear = 0;
    deque->count = 0;
}

/* Gibt den Speicher frei. */
void DequeDouble_Free(DequeDouble *deque)
{
    if (deque == NULL)
    {
        return;
    }

    free(deque->data);

    deque->data = NULL;
    deque->front = 0;
    deque->rear = 0;
    deque->count = 0;
    deque->capacity = 0;
}

/* =========================================================
   TREE
   ========================================================= */

/* Interner Helfer: erzeugt einen einzelnen Knoten. */
static TreeNodeDouble *TreeDouble_CreateNode(double value)
{
    TreeNodeDouble *node = malloc(sizeof(TreeNodeDouble));

    if (node == NULL)
    {
        return NULL;
    }

    node->value = value;
    node->parent = NULL;
    node->children = NULL;
    node->childCount = 0;
    node->childCapacity = 0;

    return node;
}

/* Interner Helfer: true, wenn node zu diesem Baum gehoert (Weg nach oben, O(Tiefe)). */
static bool TreeDouble_Belongs(const TreeDouble *tree, const TreeNodeDouble *node)
{
    if (tree == NULL || tree->root == NULL || node == NULL)
    {
        return false;
    }

    while (node->parent != NULL)
    {
        node = node->parent;
    }

    return node == tree->root;
}

/* Interner Helfer: gibt node samt Unterbaum iterativ frei (ohne Rekursion) und
   liefert die Anzahl der freigegebenen Knoten. node muss bereits abgehaengt sein. */
static size_t TreeDouble_FreeSubtree(TreeNodeDouble *node)
{
    size_t freed = 0;
    TreeNodeDouble *current = node;

    while (current != NULL)
    {
        if (current->childCount > 0)
        {
            current = current->children[current->childCount - 1];
            continue;
        }

        TreeNodeDouble *parent = (current == node) ? NULL : current->parent;

        if (parent != NULL)
        {
            parent->childCount--;
        }

        free(current->children);
        free(current);
        freed++;

        current = parent;
    }

    return freed;
}

/* Initialisiert einen leeren Baum. */
void TreeDouble_Init(TreeDouble *tree)
{
    if (tree == NULL)
    {
        return;
    }

    tree->root = NULL;
    tree->size = 0;
}

/* Fuegt ein Kind unter parent ein (parent == NULL: Wurzel) und gibt den neuen Knoten zurueck. */
TreeNodeDouble *TreeDouble_AddChild(TreeDouble *tree, TreeNodeDouble *parent, double value)
{
    if (tree == NULL)
    {
        return NULL;
    }

    if (parent == NULL)
    {
        if (tree->root != NULL)
        {
            return NULL;
        }

        TreeNodeDouble *root = TreeDouble_CreateNode(value);

        if (root == NULL)
        {
            return NULL;
        }

        tree->root = root;
        tree->size = 1;

        return root;
    }

    if (!TreeDouble_Belongs(tree, parent))
    {
        return NULL;
    }

    if (parent->childCount == parent->childCapacity)
    {
        size_t newCapacity = parent->childCapacity == 0 ? 2 : parent->childCapacity * 2;

        if (parent->childCapacity > SIZE_MAX / 2 ||
            newCapacity > SIZE_MAX / sizeof(TreeNodeDouble *))
        {
            return NULL;
        }

        TreeNodeDouble **temp = realloc(parent->children, newCapacity * sizeof(TreeNodeDouble *));

        if (temp == NULL)
        {
            return NULL;
        }

        parent->children = temp;
        parent->childCapacity = newCapacity;
    }

    TreeNodeDouble *child = TreeDouble_CreateNode(value);

    if (child == NULL)
    {
        return NULL;
    }

    child->parent = parent;
    parent->children[parent->childCount] = child;
    parent->childCount++;
    tree->size++;

    return child;
}

/* Entfernt node samt Unterbaum. */
bool TreeDouble_Remove(TreeDouble *tree, TreeNodeDouble *node)
{
    if (!TreeDouble_Belongs(tree, node))
    {
        return false;
    }

    if (node == tree->root)
    {
        TreeDouble_Clear(tree);
        return true;
    }

    TreeNodeDouble *parent = node->parent;
    size_t index = 0;

    while (index < parent->childCount && parent->children[index] != node)
    {
        index++;
    }

    if (index == parent->childCount)
    {
        return false;
    }

    memmove(&parent->children[index],
            &parent->children[index + 1],
            (parent->childCount - index - 1) * sizeof(TreeNodeDouble *));

    parent->childCount--;
    node->parent = NULL;

    tree->size -= TreeDouble_FreeSubtree(node);

    return true;
}

/* Sucht den ersten Knoten mit diesem Wert per Tiefensuche (iterativ). NULL, wenn nicht gefunden. */
TreeNodeDouble *TreeDouble_Find(const TreeDouble *tree, double value)
{
    if (tree == NULL || tree->root == NULL)
    {
        return NULL;
    }

    size_t capacity = 16;
    size_t top = 0;
    TreeNodeDouble **stack = malloc(capacity * sizeof(TreeNodeDouble *));
    TreeNodeDouble *found = NULL;

    if (stack == NULL)
    {
        return NULL;
    }

    stack[top++] = tree->root;

    while (top > 0)
    {
        TreeNodeDouble *node = stack[--top];

        if (node->value == value)
        {
            found = node;
            break;
        }

        for (size_t i = node->childCount; i > 0; i--)
        {
            if (top == capacity)
            {
                if (capacity > SIZE_MAX / 2 / sizeof(TreeNodeDouble *))
                {
                    free(stack);
                    return NULL;
                }

                TreeNodeDouble **temp = realloc(stack, capacity * 2 * sizeof(TreeNodeDouble *));

                if (temp == NULL)
                {
                    free(stack);
                    return NULL;
                }

                stack = temp;
                capacity *= 2;
            }

            stack[top++] = node->children[i - 1];
        }
    }

    free(stack);

    return found;
}

/* Gibt den Elternknoten zurueck. */
TreeNodeDouble *TreeDouble_GetParent(const TreeNodeDouble *node)
{
    return node == NULL ? NULL : node->parent;
}

/* Gibt das Kind an Position index zurueck. */
TreeNodeDouble *TreeDouble_GetChild(const TreeNodeDouble *node, size_t index)
{
    if (node == NULL || index >= node->childCount)
    {
        return NULL;
    }

    return node->children[index];
}

/* Gibt die Anzahl der direkten Kinder zurueck. */
size_t TreeDouble_GetChildCount(const TreeNodeDouble *node)
{
    return node == NULL ? 0 : node->childCount;
}

/* Gibt die Gesamtzahl aller Knoten zurueck. */
size_t TreeDouble_GetSize(const TreeDouble *tree)
{
    return tree == NULL ? 0 : tree->size;
}

/* true, wenn der Baum leer ist (auch bei NULL). */
bool TreeDouble_IsEmpty(const TreeDouble *tree)
{
    return tree == NULL || tree->root == NULL;
}

/* true, wenn node keinen Elternknoten hat. */
bool TreeDouble_IsRoot(const TreeNodeDouble *node)
{
    return node != NULL && node->parent == NULL;
}

/* true, wenn node keine Kinder hat. */
bool TreeDouble_IsLeaf(const TreeNodeDouble *node)
{
    return node != NULL && node->childCount == 0;
}

/* Entfernt alle Knoten. */
void TreeDouble_Clear(TreeDouble *tree)
{
    if (tree == NULL)
    {
        return;
    }

    if (tree->root != NULL)
    {
        TreeDouble_FreeSubtree(tree->root);
    }

    tree->root = NULL;
    tree->size = 0;
}

/* Gibt den ganzen Baum frei (wie Clear). */
void TreeDouble_Free(TreeDouble *tree)
{
    TreeDouble_Clear(tree);
}

/* =========================================================
   FLAT TREE
   ========================================================= */

/* Interner Helfer: prueft, ob index ein gueltiger Knotenindex ist. */
static bool FlatTreeDouble_IsValidIndex(const FlatTreeDouble *tree, ptrdiff_t index)
{
    return tree != NULL && tree->nodes != NULL &&
           index >= 0 && (size_t)index < tree->size;
}

/* Interner Helfer: haengt den Knoten aus der Kinderliste seines Elternknotens aus. */
static void FlatTreeDouble_Unlink(FlatTreeDouble *tree, ptrdiff_t index)
{
    FlatTreeNodeDouble *node = &tree->nodes[index];
    FlatTreeNodeDouble *parent = &tree->nodes[node->parentIndex];
    ptrdiff_t next = node->nextSiblingIndex;

    if (parent->firstChildIndex == index)
    {
        parent->firstChildIndex = next;

        if (parent->lastChildIndex == index)
        {
            parent->lastChildIndex = FLATTREE_NONE;
        }
    }
    else
    {
        ptrdiff_t previous = parent->firstChildIndex;

        while (tree->nodes[previous].nextSiblingIndex != index)
        {
            previous = tree->nodes[previous].nextSiblingIndex;
        }

        tree->nodes[previous].nextSiblingIndex = next;

        if (parent->lastChildIndex == index)
        {
            parent->lastChildIndex = previous;
        }
    }
}

/* Initialisiert einen leeren Baum. */
void FlatTreeDouble_Init(FlatTreeDouble *tree)
{
    if (tree == NULL)
    {
        return;
    }

    tree->nodes = NULL;
    tree->size = 0;
    tree->capacity = 0;
    tree->rootIndex = FLATTREE_NONE;
}

/* Fuegt einen Knoten ein und gibt seinen Index zurueck (-1 bei Fehler). */
ptrdiff_t FlatTreeDouble_AddNode(FlatTreeDouble *tree, ptrdiff_t parentIndex, double value)
{
    if (tree == NULL)
    {
        return -1;
    }

    if (parentIndex == FLATTREE_NONE)
    {
        if (tree->rootIndex != FLATTREE_NONE)
        {
            return -1;
        }
    }
    else if (!FlatTreeDouble_IsValidIndex(tree, parentIndex))
    {
        return -1;
    }

    if (tree->size == tree->capacity)
    {
        void *temp = ds_grow(tree->nodes, &tree->capacity, DS_GROWTH_DOUBLE, sizeof(FlatTreeNodeDouble));

        if (temp == NULL)
        {
            return -1;
        }

        tree->nodes = temp;
    }

    if (tree->size > (size_t)PTRDIFF_MAX)
    {
        return -1;
    }

    ptrdiff_t newIndex = (ptrdiff_t)tree->size;
    FlatTreeNodeDouble *node = &tree->nodes[newIndex];

    node->value = value;
    node->parentIndex = parentIndex;
    node->firstChildIndex = FLATTREE_NONE;
    node->lastChildIndex = FLATTREE_NONE;
    node->nextSiblingIndex = FLATTREE_NONE;

    if (parentIndex == FLATTREE_NONE)
    {
        tree->rootIndex = newIndex;
    }
    else
    {
        FlatTreeNodeDouble *parent = &tree->nodes[parentIndex];

        if (parent->firstChildIndex == FLATTREE_NONE)
        {
            parent->firstChildIndex = newIndex;
        }
        else
        {
            tree->nodes[parent->lastChildIndex].nextSiblingIndex = newIndex;
        }

        parent->lastChildIndex = newIndex;
    }

    tree->size++;

    return newIndex;
}

/* Entfernt den Knoten samt Unterbaum und komprimiert das Array (Indizes koennen sich aendern).
   Kinder haben immer einen groesseren Index als ihr Elternknoten, das nutzt die Markierung. */
bool FlatTreeDouble_Remove(FlatTreeDouble *tree, ptrdiff_t index)
{
    if (!FlatTreeDouble_IsValidIndex(tree, index))
    {
        return false;
    }

    if (index == tree->rootIndex)
    {
        FlatTreeDouble_Clear(tree);
        return true;
    }

    size_t oldSize = tree->size;

    if (oldSize > SIZE_MAX / sizeof(ptrdiff_t))
    {
        return false;
    }

    /* map[i] == -1: Knoten wird entfernt, sonst spaeter der neue Index. */
    ptrdiff_t *map = calloc(oldSize, sizeof(ptrdiff_t));

    if (map == NULL)
    {
        return false;
    }

    FlatTreeDouble_Unlink(tree, index);

    map[index] = -1;

    for (size_t i = (size_t)index + 1; i < oldSize; i++)
    {
        ptrdiff_t parent = tree->nodes[i].parentIndex;

        if (parent != FLATTREE_NONE && map[parent] == -1)
        {
            map[i] = -1;
        }
    }

    size_t newSize = 0;

    for (size_t i = 0; i < oldSize; i++)
    {
        if (map[i] != -1)
        {
            map[i] = (ptrdiff_t)newSize;
            newSize++;
        }
    }

    for (size_t i = 0; i < oldSize; i++)
    {
        if (map[i] != -1)
        {
            tree->nodes[map[i]] = tree->nodes[i];
        }
    }

    for (size_t i = 0; i < newSize; i++)
    {
        FlatTreeNodeDouble *node = &tree->nodes[i];

        if (node->parentIndex != FLATTREE_NONE)
        {
            node->parentIndex = map[node->parentIndex];
        }

        if (node->firstChildIndex != FLATTREE_NONE)
        {
            node->firstChildIndex = map[node->firstChildIndex];
        }

        if (node->lastChildIndex != FLATTREE_NONE)
        {
            node->lastChildIndex = map[node->lastChildIndex];
        }

        if (node->nextSiblingIndex != FLATTREE_NONE)
        {
            node->nextSiblingIndex = map[node->nextSiblingIndex];
        }
    }

    tree->rootIndex = map[tree->rootIndex];
    tree->size = newSize;

    free(map);

    return true;
}

/* Sucht den ersten Knoten mit diesem Wert. */
ptrdiff_t FlatTreeDouble_Find(const FlatTreeDouble *tree, double value)
{
    if (tree == NULL || tree->nodes == NULL)
    {
        return -1;
    }

    for (size_t i = 0; i < tree->size; i++)
    {
        if (tree->nodes[i].value == value)
        {
            return (ptrdiff_t)i;
        }
    }

    return -1;
}

/* Gibt den Elternindex zurueck. */
ptrdiff_t FlatTreeDouble_GetParent(const FlatTreeDouble *tree, ptrdiff_t index)
{
    return FlatTreeDouble_IsValidIndex(tree, index) ? tree->nodes[index].parentIndex : -1;
}

/* Gibt den Index des ersten Kindes zurueck. */
ptrdiff_t FlatTreeDouble_GetFirstChild(const FlatTreeDouble *tree, ptrdiff_t index)
{
    return FlatTreeDouble_IsValidIndex(tree, index) ? tree->nodes[index].firstChildIndex : -1;
}

/* Gibt den Index des naechsten Geschwisters zurueck. */
ptrdiff_t FlatTreeDouble_GetNextSibling(const FlatTreeDouble *tree, ptrdiff_t index)
{
    return FlatTreeDouble_IsValidIndex(tree, index) ? tree->nodes[index].nextSiblingIndex : -1;
}

/* Zaehlt die direkten Kinder. */
ptrdiff_t FlatTreeDouble_GetChildCount(const FlatTreeDouble *tree, ptrdiff_t index)
{
    if (!FlatTreeDouble_IsValidIndex(tree, index))
    {
        return -1;
    }

    ptrdiff_t count = 0;
    ptrdiff_t child = tree->nodes[index].firstChildIndex;

    while (child != FLATTREE_NONE)
    {
        count++;
        child = tree->nodes[child].nextSiblingIndex;
    }

    return count;
}

/* Gibt die Anzahl aller Knoten zurueck. */
size_t FlatTreeDouble_GetSize(const FlatTreeDouble *tree)
{
    return tree == NULL ? 0 : tree->size;
}

/* true, wenn der Baum leer ist (auch bei NULL). */
bool FlatTreeDouble_IsEmpty(const FlatTreeDouble *tree)
{
    return tree == NULL || tree->size == 0;
}

/* true, wenn index die Wurzel ist. */
bool FlatTreeDouble_IsRoot(const FlatTreeDouble *tree, ptrdiff_t index)
{
    return FlatTreeDouble_IsValidIndex(tree, index) && index == tree->rootIndex;
}

/* true, wenn der Knoten keine Kinder hat. */
bool FlatTreeDouble_IsLeaf(const FlatTreeDouble *tree, ptrdiff_t index)
{
    return FlatTreeDouble_IsValidIndex(tree, index) &&
           tree->nodes[index].firstChildIndex == FLATTREE_NONE;
}

/* Entfernt alle Knoten, der Speicher bleibt erhalten. */
void FlatTreeDouble_Clear(FlatTreeDouble *tree)
{
    if (tree == NULL)
    {
        return;
    }

    tree->size = 0;
    tree->rootIndex = FLATTREE_NONE;
}

/* Gibt den Speicher frei. */
void FlatTreeDouble_Free(FlatTreeDouble *tree)
{
    if (tree == NULL)
    {
        return;
    }

    free(tree->nodes);

    tree->nodes = NULL;
    tree->size = 0;
    tree->capacity = 0;
    tree->rootIndex = FLATTREE_NONE;
}

/* =========================================================
   BINARY TREE
   ========================================================= */

/* Interner Helfer: zaehlt die Knoten eines Unterbaums. */
static size_t BinaryTreeDouble_CountNodes(const BinaryTreeNodeDouble *node)
{
    if (node == NULL)
    {
        return 0;
    }

    return 1 + BinaryTreeDouble_CountNodes(node->left) + BinaryTreeDouble_CountNodes(node->right);
}

/* Interner Helfer: berechnet die Hoehe eines Unterbaums. */
static size_t BinaryTreeDouble_NodeHeight(const BinaryTreeNodeDouble *node)
{
    if (node == NULL)
    {
        return 0;
    }

    size_t left = BinaryTreeDouble_NodeHeight(node->left);
    size_t right = BinaryTreeDouble_NodeHeight(node->right);

    return (left > right ? left : right) + 1;
}

/* Interner Helfer: sucht einen Wert in einem Unterbaum. */
static bool BinaryTreeDouble_ContainsValue(const BinaryTreeNodeDouble *node, double value)
{
    if (node == NULL)
    {
        return false;
    }

    return node->value == value ||
           BinaryTreeDouble_ContainsValue(node->left, value) ||
           BinaryTreeDouble_ContainsValue(node->right, value);
}

/* Interner Helfer: true, wenn node zu diesem Baum gehoert (Weg nach oben, O(Tiefe)). */
static bool BinaryTreeDouble_Belongs(const BinaryTreeDouble *tree, const BinaryTreeNodeDouble *node)
{
    if (tree == NULL || tree->root == NULL || node == NULL)
    {
        return false;
    }

    while (node->parent != NULL)
    {
        node = node->parent;
    }

    return node == tree->root;
}

/* Interner Helfer: besucht Wurzel, links, rechts. */
static void BinaryTreeDouble_WalkPreorder(const BinaryTreeNodeDouble *node,
                                    BinaryTreeVisitFnDouble visit,
                                    void *context)
{
    if (node == NULL)
    {
        return;
    }

    visit(node->value, context);
    BinaryTreeDouble_WalkPreorder(node->left, visit, context);
    BinaryTreeDouble_WalkPreorder(node->right, visit, context);
}

/* Interner Helfer: besucht links, Wurzel, rechts. */
static void BinaryTreeDouble_WalkInorder(const BinaryTreeNodeDouble *node,
                                   BinaryTreeVisitFnDouble visit,
                                   void *context)
{
    if (node == NULL)
    {
        return;
    }

    BinaryTreeDouble_WalkInorder(node->left, visit, context);
    visit(node->value, context);
    BinaryTreeDouble_WalkInorder(node->right, visit, context);
}

/* Interner Helfer: besucht links, rechts, Wurzel. */
static void BinaryTreeDouble_WalkPostorder(const BinaryTreeNodeDouble *node,
                                     BinaryTreeVisitFnDouble visit,
                                     void *context)
{
    if (node == NULL)
    {
        return;
    }

    BinaryTreeDouble_WalkPostorder(node->left, visit, context);
    BinaryTreeDouble_WalkPostorder(node->right, visit, context);
    visit(node->value, context);
}

/* Initialisiert einen leeren Baum. */
bool BinaryTreeDouble_Init(BinaryTreeDouble *tree)
{
    if (tree == NULL)
    {
        return false;
    }

    tree->root = NULL;
    tree->size = 0;

    return true;
}

/* Erzeugt einen einzelnen, unverbundenen Knoten. */
BinaryTreeNodeDouble *BinaryTreeDouble_CreateNode(double value)
{
    BinaryTreeNodeDouble *node = malloc(sizeof(BinaryTreeNodeDouble));

    if (node == NULL)
    {
        return NULL;
    }

    node->value = value;
    node->parent = NULL;
    node->left = NULL;
    node->right = NULL;

    return node;
}

/* Setzt node als Wurzel des leeren Baums. */
bool BinaryTreeDouble_SetRoot(BinaryTreeDouble *tree, BinaryTreeNodeDouble *node)
{
    if (tree == NULL || node == NULL || tree->root != NULL || node->parent != NULL)
    {
        return false;
    }

    tree->root = node;
    tree->size = BinaryTreeDouble_CountNodes(node);

    return true;
}

/* Interner Helfer: gemeinsame Pruefungen fuer SetLeft und SetRight. */
static bool BinaryTreeDouble_CanAttach(const BinaryTreeDouble *tree,
                                 const BinaryTreeNodeDouble *parent,
                                 const BinaryTreeNodeDouble *child,
                                 size_t *count)
{
    if (tree == NULL || parent == NULL || child == NULL)
    {
        return false;
    }

    /* child muss frei sein und darf nicht schon die Wurzel sein (das waere ein Zyklus). */
    if (child->parent != NULL || child == tree->root)
    {
        return false;
    }

    if (!BinaryTreeDouble_Belongs(tree, parent))
    {
        return false;
    }

    *count = BinaryTreeDouble_CountNodes(child);

    return *count <= SIZE_MAX - tree->size;
}

/* Haengt child als linkes Kind an parent. */
bool BinaryTreeDouble_SetLeft(BinaryTreeDouble *tree, BinaryTreeNodeDouble *parent, BinaryTreeNodeDouble *child)
{
    size_t count;

    if (!BinaryTreeDouble_CanAttach(tree, parent, child, &count) || parent->left != NULL)
    {
        return false;
    }

    parent->left = child;
    child->parent = parent;
    tree->size += count;

    return true;
}

/* Haengt child als rechtes Kind an parent. */
bool BinaryTreeDouble_SetRight(BinaryTreeDouble *tree, BinaryTreeNodeDouble *parent, BinaryTreeNodeDouble *child)
{
    size_t count;

    if (!BinaryTreeDouble_CanAttach(tree, parent, child, &count) || parent->right != NULL)
    {
        return false;
    }

    parent->right = child;
    child->parent = parent;
    tree->size += count;

    return true;
}

/* Gibt das linke Kind zurueck. */
BinaryTreeNodeDouble *BinaryTreeDouble_GetLeft(const BinaryTreeNodeDouble *node)
{
    return node == NULL ? NULL : node->left;
}

/* Gibt das rechte Kind zurueck. */
BinaryTreeNodeDouble *BinaryTreeDouble_GetRight(const BinaryTreeNodeDouble *node)
{
    return node == NULL ? NULL : node->right;
}

/* true, wenn der Wert irgendwo im Baum vorkommt. */
bool BinaryTreeDouble_Contains(const BinaryTreeDouble *tree, double value)
{
    return tree != NULL && BinaryTreeDouble_ContainsValue(tree->root, value);
}

/* Gibt die Anzahl aller Knoten zurueck. */
size_t BinaryTreeDouble_Count(const BinaryTreeDouble *tree)
{
    return tree == NULL ? 0 : tree->size;
}

/* Gibt die Hoehe des Baums zurueck. */
size_t BinaryTreeDouble_Height(const BinaryTreeDouble *tree)
{
    return tree == NULL ? 0 : BinaryTreeDouble_NodeHeight(tree->root);
}

/* true, wenn der Baum leer ist (auch bei NULL). */
bool BinaryTreeDouble_IsEmpty(const BinaryTreeDouble *tree)
{
    return tree == NULL || tree->root == NULL;
}

/* Besucht alle Werte: Wurzel, links, rechts. */
void BinaryTreeDouble_Preorder(const BinaryTreeDouble *tree, BinaryTreeVisitFnDouble visit, void *context)
{
    if (tree != NULL && visit != NULL)
    {
        BinaryTreeDouble_WalkPreorder(tree->root, visit, context);
    }
}

/* Besucht alle Werte: links, Wurzel, rechts. */
void BinaryTreeDouble_Inorder(const BinaryTreeDouble *tree, BinaryTreeVisitFnDouble visit, void *context)
{
    if (tree != NULL && visit != NULL)
    {
        BinaryTreeDouble_WalkInorder(tree->root, visit, context);
    }
}

/* Besucht alle Werte: links, rechts, Wurzel. */
void BinaryTreeDouble_Postorder(const BinaryTreeDouble *tree, BinaryTreeVisitFnDouble visit, void *context)
{
    if (tree != NULL && visit != NULL)
    {
        BinaryTreeDouble_WalkPostorder(tree->root, visit, context);
    }
}

/* Gibt alle Knoten iterativ frei (kein Stack-Ueberlauf bei sehr tiefen Baeumen). */
void BinaryTreeDouble_Clear(BinaryTreeDouble *tree)
{
    if (tree == NULL)
    {
        return;
    }

    BinaryTreeNodeDouble *current = tree->root;

    while (current != NULL)
    {
        if (current->left != NULL)
        {
            current = current->left;
        }
        else if (current->right != NULL)
        {
            current = current->right;
        }
        else
        {
            BinaryTreeNodeDouble *parent = current->parent;

            if (parent != NULL)
            {
                if (parent->left == current)
                {
                    parent->left = NULL;
                }
                else
                {
                    parent->right = NULL;
                }
            }

            free(current);

            current = parent;
        }
    }

    tree->root = NULL;
    tree->size = 0;
}

/* Gibt den ganzen Baum frei (wie Clear). */
void BinaryTreeDouble_Free(BinaryTreeDouble *tree)
{
    BinaryTreeDouble_Clear(tree);
}
