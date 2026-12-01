
#ifndef DATA_STRUCTURES_H
#define DATA_STRUCTURES_H
 
/*
 * Bibliothek mit Datenstrukturen fuer int, long, float und double (reines C, C11).
 *
 * Namensschema:
 *   int:    DynamicArray_Push(...)        Typ: DynamicArray
 *   long:   DynamicArrayLong_Push(...)    Typ: DynamicArrayLong
 *   float:  DynamicArrayFloat_Push(...)   Typ: DynamicArrayFloat
 *   double: DynamicArrayDouble_Push(...)  Typ: DynamicArrayDouble
 *   Der Graph ist unabhaengig vom Datentyp (Graph_...).
 *   HashTable, HashSet und BloomFilter gibt es nur fuer int und long, weil
 *   Gleitkommazahlen als Hash-Schluessel unzuverlaessig sind (z. B. 0.0 und -0.0, NaN).
 *   Bei float/double vergleichen IndexOf/Contains mit ==.
 *
 * Allgemeine Regeln:
 *  - Funktionen mit bool-Rueckgabe liefern true bei Erfolg, false bei Fehler
 *    (ungueltiger Parameter, ungueltiger Index, Speichermangel).
 *  - Ein NULL-Zeiger als Struktur gilt bei IsEmpty als "leer" (true),
 *    bei allen anderen Abfragen (IsRoot, IsLeaf, ...) als false.
 *  - Nach jedem Init (auch nach einem fehlgeschlagenen) darf Free aufgerufen werden.
 *  - Groessen und Anzahlen sind size_t, "kein Index" wird mit -1 (ptrdiff_t) gemeldet.
 *  - Wachstum (DsGrowth): DS_GROWTH_PLUS_ONE vergroessert um 1 Platz,
 *    DS_GROWTH_DOUBLE verdoppelt die Kapazitaet.
 */
 
#include <stdbool.h>
#include <stddef.h>
 
#ifdef __cplusplus
extern "C" {
#endif
 
/* Wachstumsstrategie fuer Strukturen, die bei Bedarf Speicher nachfordern. */
typedef enum
{
    DS_GROWTH_PLUS_ONE = 0,
    DS_GROWTH_DOUBLE = 1
} DsGrowth;
 
/* Heap-Modus: HEAP_MIN = kleinster Wert oben, HEAP_MAX = groesster Wert oben. */
typedef enum
{
    HEAP_MIN = 0,
    HEAP_MAX = 1
} HeapMode;
 
/* Wert fuer "kein Knoten" (z. B. Elternindex der Wurzel im FlatTree). */
#define FLATTREE_NONE ((ptrdiff_t)-1)
 
/* ===================== GRAPH (Adjazenzmatrix) ===================== */
 
typedef struct
{
    bool *adjacency_matrix;
    size_t vertex_count;
    size_t edge_count;
    bool directed;
} Graph;
 
/* Initialisiert einen Graphen mit vertex_count Knoten (> 0). */
bool Graph_Init(Graph *graph, size_t vertex_count, bool directed);
/* Fuegt eine Kante ein (bei ungerichteten Graphen in beide Richtungen). false, wenn schon vorhanden. */
bool Graph_AddEdge(Graph *graph, size_t source, size_t destination);
/* Entfernt eine Kante. false, wenn sie nicht existiert. */
bool Graph_RemoveEdge(Graph *graph, size_t source, size_t destination);
/* true, wenn die Kante existiert. */
bool Graph_HasEdge(const Graph *graph, size_t source, size_t destination);
/* Gibt die Anzahl der Knoten zurueck. */
size_t Graph_GetVertexCount(const Graph *graph);
/* Gibt die Anzahl der Kanten zurueck (ungerichtet: jede Kante einmal). */
size_t Graph_GetEdgeCount(const Graph *graph);
/* Anzahl der ausgehenden Nachbarn von vertex (-1 bei ungueltigem Knoten). */
ptrdiff_t Graph_GetNeighborCount(const Graph *graph, size_t vertex);
/* Entfernt alle Kanten. */
void Graph_Clear(Graph *graph);
/* Gibt den Speicher frei. */
void Graph_Free(Graph *graph);
 
/* ======================================================================
   Datentyp int
   ====================================================================== */
 
/* ===================== DYNAMIC ARRAY - int ===================== */
 
typedef struct
{
    int *data;
    size_t count;
    size_t capacity;
    DsGrowth growth;
} DynamicArray;
 
/* Initialisiert das Array (capacity darf 0 sein). */
bool DynamicArray_Init(DynamicArray *array, size_t capacity, DsGrowth growth);
/* Haengt value am Ende an. */
bool DynamicArray_Push(DynamicArray *array, int value);
/* Entfernt das letzte Element und liefert es in *value. */
bool DynamicArray_Pop(DynamicArray *array, int *value);
/* Fuegt value an Position index ein (0..count). */
bool DynamicArray_Insert(DynamicArray *array, size_t index, int value);
/* Entfernt das Element an Position index. */
bool DynamicArray_Remove(DynamicArray *array, size_t index);
/* Liest das Element an Position index nach *value. */
bool DynamicArray_Get(const DynamicArray *array, size_t index, int *value);
/* Ueberschreibt das Element an Position index. */
bool DynamicArray_Set(DynamicArray *array, size_t index, int value);
/* Gibt die Anzahl der Elemente zurueck. */
size_t DynamicArray_GetCount(const DynamicArray *array);
/* Gibt die aktuelle Kapazitaet zurueck. */
size_t DynamicArray_GetCapacity(const DynamicArray *array);
/* Entfernt alle Elemente, behaelt den Speicher. */
void DynamicArray_Clear(DynamicArray *array);
/* Gibt den Speicher frei. */
void DynamicArray_Free(DynamicArray *array);
 
/* ===================== LINKED LIST - int ===================== */
 
typedef struct LinkedListNode
{
    int value;
    struct LinkedListNode *next;
} LinkedListNode;
 
typedef struct
{
    LinkedListNode *head;
    LinkedListNode *tail;
    size_t size;
} LinkedList;
 
/* Initialisiert eine leere Liste. */
void LinkedList_Init(LinkedList *list);
/* Fuegt value vorn ein (O(1)). */
bool LinkedList_PushFront(LinkedList *list, int value);
/* Fuegt value hinten ein (O(1) dank tail-Zeiger). */
bool LinkedList_PushBack(LinkedList *list, int value);
/* Fuegt value an Position index ein (0..size). */
bool LinkedList_Insert(LinkedList *list, size_t index, int value);
/* Entfernt das Element an Position index. */
bool LinkedList_Remove(LinkedList *list, size_t index);
/* Liest das Element an Position index nach *value. */
bool LinkedList_Get(const LinkedList *list, size_t index, int *value);
/* Ueberschreibt das Element an Position index. */
bool LinkedList_Set(LinkedList *list, size_t index, int value);
/* Index des ersten Elements mit diesem Wert, sonst -1. */
ptrdiff_t LinkedList_IndexOf(const LinkedList *list, int value);
/* true, wenn der Wert vorkommt. */
bool LinkedList_Contains(const LinkedList *list, int value);
/* Gibt die Anzahl der Elemente zurueck. */
size_t LinkedList_GetCount(const LinkedList *list);
/* Gibt alle Knoten frei, die Liste bleibt benutzbar. */
void LinkedList_Clear(LinkedList *list);
/* Gibt alle Knoten frei. */
void LinkedList_Free(LinkedList *list);
 
/* ===================== STACK - int ===================== */
 
typedef struct
{
    int *data;
    size_t count;
    size_t capacity;
    DsGrowth growth;
} Stack;
 
/* Initialisiert den Stack (capacity darf 0 sein). */
bool Stack_Init(Stack *stack, size_t capacity, DsGrowth growth);
/* Legt value oben auf den Stack. */
bool Stack_Push(Stack *stack, int value);
/* Nimmt das oberste Element herunter und liefert es in *value. */
bool Stack_Pop(Stack *stack, int *value);
/* Liest das oberste Element, ohne es zu entfernen. */
bool Stack_Peek(const Stack *stack, int *value);
/* true, wenn der Stack leer ist. */
bool Stack_IsEmpty(const Stack *stack);
/* Gibt die Anzahl der Elemente zurueck. */
size_t Stack_GetCount(const Stack *stack);
/* Entfernt alle Elemente, behaelt den Speicher. */
void Stack_Clear(Stack *stack);
/* Gibt den Speicher frei. */
void Stack_Free(Stack *stack);
 
/* ===================== QUEUE (Ringpuffer, waechst bei Bedarf) - int ===================== */
 
typedef struct
{
    int *data;
    size_t front;
    size_t rear;
    size_t count;
    size_t capacity;
    DsGrowth growth;
} Queue;
 
/* Initialisiert die Queue (capacity darf 0 sein). */
bool Queue_Init(Queue *queue, size_t capacity, DsGrowth growth);
/* Haengt value hinten an, waechst bei Bedarf. */
bool Queue_Enqueue(Queue *queue, int value);
/* Entfernt das vorderste Element und liefert es in *value. */
bool Queue_Dequeue(Queue *queue, int *value);
/* Liest das vorderste Element, ohne es zu entfernen. */
bool Queue_Peek(const Queue *queue, int *value);
/* true, wenn die Queue leer ist. */
bool Queue_IsEmpty(const Queue *queue);
/* Gibt die Anzahl der Elemente zurueck. */
size_t Queue_GetCount(const Queue *queue);
/* Entfernt alle Elemente, behaelt den Speicher. */
void Queue_Clear(Queue *queue);
/* Gibt den Speicher frei. */
void Queue_Free(Queue *queue);
 
/* ===================== HASH TABLE (offene Adressierung, waechst automatisch) - int ===================== */
 
typedef struct
{
    int *keys;
    int *values;
    bool *used;
    size_t capacity;
    size_t count;
} HashTable;
 
/* Initialisiert die Tabelle (Mindestkapazitaet 8, Vergroesserung ab 75 % Fuellung). */
bool HashTable_Init(HashTable *table, size_t capacity);
/* Fuegt key/value ein oder ueberschreibt den Wert, wenn key schon existiert. */
bool HashTable_Insert(HashTable *table, int key, int value);
/* Liest den Wert zu key nach *value. */
bool HashTable_Get(const HashTable *table, int key, int *value);
/* Entfernt key (ohne andere Eintraege zu verlieren). */
bool HashTable_Remove(HashTable *table, int key);
/* true, wenn key vorhanden ist. */
bool HashTable_Contains(const HashTable *table, int key);
/* Gibt die Anzahl der Eintraege zurueck. */
size_t HashTable_GetCount(const HashTable *table);
/* Entfernt alle Eintraege, behaelt den Speicher. */
void HashTable_Clear(HashTable *table);
/* Gibt den Speicher frei. */
void HashTable_Free(HashTable *table);
 
/* ===================== HEAP (Min- oder Max-Heap) - int ===================== */
 
typedef struct
{
    int *data;
    size_t size;
    size_t capacity;
    HeapMode mode;
    DsGrowth growth;
} Heap;
 
/* Initialisiert den Heap (capacity darf 0 sein). Ersetzt den alten MaxHeap (mode = HEAP_MAX). */
bool Heap_Init(Heap *heap, size_t capacity, HeapMode mode, DsGrowth growth);
/* Fuegt value ein (O(log n)). */
bool Heap_Push(Heap *heap, int value);
/* Entfernt das oberste Element und liefert es in *value (O(log n)). */
bool Heap_Pop(Heap *heap, int *value);
/* Liest das oberste Element, ohne es zu entfernen. */
bool Heap_Peek(const Heap *heap, int *value);
/* true, wenn der Heap leer ist. */
bool Heap_IsEmpty(const Heap *heap);
/* Gibt die Anzahl der Elemente zurueck. */
size_t Heap_GetCount(const Heap *heap);
/* Entfernt alle Elemente, behaelt den Speicher. */
void Heap_Clear(Heap *heap);
/* Gibt den Speicher frei. */
void Heap_Free(Heap *heap);
 
/* ===================== PRIORITY QUEUE (stabil: gleiche Prioritaet = Einfuegereihenfolge) - int ===================== */
 
typedef struct
{
    int value;
    int priority;
    size_t order;
} PriorityQueueNode;
 
typedef struct
{
    PriorityQueueNode *data;
    size_t size;
    size_t capacity;
    size_t nextOrder;
    HeapMode mode;
    DsGrowth growth;
} PriorityQueue;
 
/* Initialisiert die Queue. HEAP_MIN = kleinste Zahl hat Vorrang, HEAP_MAX = groesste. */
bool PriorityQueue_Init(PriorityQueue *queue, size_t capacity, HeapMode mode, DsGrowth growth);
/* Fuegt value mit priority ein. */
bool PriorityQueue_Enqueue(PriorityQueue *queue, int value, int priority);
/* Entfernt das wichtigste Element (priority darf NULL sein). */
bool PriorityQueue_Dequeue(PriorityQueue *queue, int *value, int *priority);
/* Liest das wichtigste Element ohne Entfernen (priority darf NULL sein). */
bool PriorityQueue_Peek(const PriorityQueue *queue, int *value, int *priority);
/* true, wenn die Queue leer ist. */
bool PriorityQueue_IsEmpty(const PriorityQueue *queue);
/* Gibt die Anzahl der Elemente zurueck. */
size_t PriorityQueue_GetCount(const PriorityQueue *queue);
/* Entfernt alle Elemente, behaelt den Speicher. */
void PriorityQueue_Clear(PriorityQueue *queue);
/* Gibt den Speicher frei. */
void PriorityQueue_Free(PriorityQueue *queue);
 
/* ===================== HASH SET - int ===================== */
 
typedef struct
{
    HashTable table;
} HashSet;
 
/* Initialisiert die Menge. */
bool HashSet_Init(HashSet *set, size_t capacity);
/* Fuegt value ein. false, wenn schon vorhanden oder bei Fehler. */
bool HashSet_Insert(HashSet *set, int value);
/* true, wenn value enthalten ist. */
bool HashSet_Contains(const HashSet *set, int value);
/* Entfernt value. false, wenn nicht vorhanden. */
bool HashSet_Remove(HashSet *set, int value);
/* Gibt die Anzahl der Elemente zurueck. */
size_t HashSet_GetCount(const HashSet *set);
/* Entfernt alle Elemente. */
void HashSet_Clear(HashSet *set);
/* Gibt den Speicher frei. */
void HashSet_Free(HashSet *set);
 
/* ===================== DOUBLY LINKED LIST - int ===================== */
 
typedef struct DoublyLinkedListNode
{
    int value;
    struct DoublyLinkedListNode *prev;
    struct DoublyLinkedListNode *next;
} DoublyLinkedListNode;
 
typedef struct
{
    DoublyLinkedListNode *head;
    DoublyLinkedListNode *tail;
    size_t size;
} DoublyLinkedList;
 
/* Initialisiert eine leere Liste. */
void DoublyLinkedList_Init(DoublyLinkedList *list);
/* Fuegt value vorn ein. */
bool DoublyLinkedList_PushFront(DoublyLinkedList *list, int value);
/* Fuegt value hinten ein. */
bool DoublyLinkedList_PushBack(DoublyLinkedList *list, int value);
/* Fuegt value an Position index ein (0..size). */
bool DoublyLinkedList_Insert(DoublyLinkedList *list, size_t index, int value);
/* Entfernt das Element an Position index. */
bool DoublyLinkedList_Remove(DoublyLinkedList *list, size_t index);
/* Ueberschreibt das Element an Position index. */
bool DoublyLinkedList_Set(DoublyLinkedList *list, size_t index, int value);
/* Liest das Element an Position index nach *value. */
bool DoublyLinkedList_Get(const DoublyLinkedList *list, size_t index, int *value);
/* Index des ersten Elements mit diesem Wert, sonst -1. */
ptrdiff_t DoublyLinkedList_IndexOf(const DoublyLinkedList *list, int value);
/* true, wenn der Wert vorkommt. */
bool DoublyLinkedList_Contains(const DoublyLinkedList *list, int value);
/* Gibt die Anzahl der Elemente zurueck. */
size_t DoublyLinkedList_GetCount(const DoublyLinkedList *list);
/* Gibt alle Knoten frei, die Liste bleibt benutzbar. */
void DoublyLinkedList_Clear(DoublyLinkedList *list);
/* Gibt alle Knoten frei. */
void DoublyLinkedList_Free(DoublyLinkedList *list);
 
/* ===================== RING BUFFER (feste Kapazitaet) - int ===================== */
 
typedef struct
{
    int *data;
    size_t head;
    size_t tail;
    size_t count;
    size_t capacity;
} RingBuffer;
 
/* Initialisiert den Puffer (capacity muss > 0 sein). */
bool RingBuffer_Init(RingBuffer *buffer, size_t capacity);
/* Schreibt value ans Ende. false, wenn der Puffer voll ist. */
bool RingBuffer_Write(RingBuffer *buffer, int value);
/* Liest und entfernt das aelteste Element. */
bool RingBuffer_Read(RingBuffer *buffer, int *value);
/* Liest das aelteste Element ohne Entfernen. */
bool RingBuffer_Peek(const RingBuffer *buffer, int *value);
/* true, wenn der Puffer leer ist. */
bool RingBuffer_IsEmpty(const RingBuffer *buffer);
/* true, wenn der Puffer voll ist. */
bool RingBuffer_IsFull(const RingBuffer *buffer);
/* Gibt die Anzahl der Elemente zurueck. */
size_t RingBuffer_GetCount(const RingBuffer *buffer);
/* Gibt die feste Kapazitaet zurueck. */
size_t RingBuffer_GetCapacity(const RingBuffer *buffer);
/* Leert den Puffer. */
void RingBuffer_Clear(RingBuffer *buffer);
/* Gibt den Speicher frei. */
void RingBuffer_Free(RingBuffer *buffer);
 
/* ===================== DEQUE (feste Kapazitaet) - int ===================== */
 
typedef struct
{
    int *data;
    size_t front;
    size_t rear;
    size_t count;
    size_t capacity;
} Deque;
 
/* Initialisiert die Deque (capacity muss > 0 sein). */
bool Deque_Init(Deque *deque, size_t capacity);
/* Fuegt value vorn ein. false, wenn voll. */
bool Deque_PushFront(Deque *deque, int value);
/* Fuegt value hinten ein. false, wenn voll. */
bool Deque_PushBack(Deque *deque, int value);
/* Entfernt das vordere Element und liefert es in *value. */
bool Deque_PopFront(Deque *deque, int *value);
/* Entfernt das hintere Element und liefert es in *value. */
bool Deque_PopBack(Deque *deque, int *value);
/* Liest das vordere Element ohne Entfernen. */
bool Deque_PeekFront(const Deque *deque, int *value);
/* Liest das hintere Element ohne Entfernen. */
bool Deque_PeekBack(const Deque *deque, int *value);
/* true, wenn die Deque leer ist. */
bool Deque_IsEmpty(const Deque *deque);
/* true, wenn die Deque voll ist. */
bool Deque_IsFull(const Deque *deque);
/* Gibt die Anzahl der Elemente zurueck. */
size_t Deque_GetCount(const Deque *deque);
/* Leert die Deque. */
void Deque_Clear(Deque *deque);
/* Gibt den Speicher frei. */
void Deque_Free(Deque *deque);
 
/* ===================== TREE (Zeiger-basiert, beliebig viele Kinder) - int ===================== */
 
typedef struct TreeNode
{
    int value;
    struct TreeNode *parent;
    struct TreeNode **children;
    size_t childCount;
    size_t childCapacity;
} TreeNode;
 
typedef struct
{
    TreeNode *root;
    size_t size;
} Tree;
 
/* Initialisiert einen leeren Baum. */
void Tree_Init(Tree *tree);
/* Fuegt ein Kind unter parent ein und gibt den neuen Knoten zurueck (NULL bei Fehler).
   parent == NULL erzeugt die Wurzel (nur im leeren Baum). */
TreeNode *Tree_AddChild(Tree *tree, TreeNode *parent, int value);
/* Entfernt node samt Unterbaum. */
bool Tree_Remove(Tree *tree, TreeNode *node);
/* Sucht den ersten Knoten mit diesem Wert (Tiefensuche), sonst NULL. */
TreeNode *Tree_Find(const Tree *tree, int value);
/* Gibt den Elternknoten zurueck (NULL bei der Wurzel). */
TreeNode *Tree_GetParent(const TreeNode *node);
/* Gibt das Kind an Position index zurueck, sonst NULL. */
TreeNode *Tree_GetChild(const TreeNode *node, size_t index);
/* Gibt die Anzahl der direkten Kinder zurueck. */
size_t Tree_GetChildCount(const TreeNode *node);
/* Gibt die Gesamtzahl aller Knoten zurueck. */
size_t Tree_GetSize(const Tree *tree);
/* true, wenn der Baum leer ist. */
bool Tree_IsEmpty(const Tree *tree);
/* true, wenn node die Wurzel ist (keinen Elternknoten hat). */
bool Tree_IsRoot(const TreeNode *node);
/* true, wenn node keine Kinder hat. */
bool Tree_IsLeaf(const TreeNode *node);
/* Entfernt alle Knoten. */
void Tree_Clear(Tree *tree);
/* Gibt den ganzen Baum frei. */
void Tree_Free(Tree *tree);
 
/* ===================== FLAT TREE (Knoten in einem Array) - int ===================== */
 
typedef struct
{
    int value;
    ptrdiff_t parentIndex;
    ptrdiff_t firstChildIndex;
    ptrdiff_t lastChildIndex;
    ptrdiff_t nextSiblingIndex;
} FlatTreeNode;
 
typedef struct
{
    FlatTreeNode *nodes;
    size_t size;
    size_t capacity;
    ptrdiff_t rootIndex;
} FlatTree;
 
/* Initialisiert einen leeren Baum. */
void FlatTree_Init(FlatTree *tree);
/* Fuegt einen Knoten ein und gibt seinen Index zurueck (-1 bei Fehler).
   parentIndex == FLATTREE_NONE erzeugt die Wurzel (nur im leeren Baum). */
ptrdiff_t FlatTree_AddNode(FlatTree *tree, ptrdiff_t parentIndex, int value);
/* Entfernt den Knoten samt Unterbaum. ACHTUNG: Indizes anderer Knoten koennen sich aendern. */
bool FlatTree_Remove(FlatTree *tree, ptrdiff_t index);
/* Index des ersten Knotens mit diesem Wert, sonst -1. */
ptrdiff_t FlatTree_Find(const FlatTree *tree, int value);
/* Index des Elternknotens, sonst -1. */
ptrdiff_t FlatTree_GetParent(const FlatTree *tree, ptrdiff_t index);
/* Index des ersten Kindes, sonst -1. */
ptrdiff_t FlatTree_GetFirstChild(const FlatTree *tree, ptrdiff_t index);
/* Index des naechsten Geschwisters, sonst -1. */
ptrdiff_t FlatTree_GetNextSibling(const FlatTree *tree, ptrdiff_t index);
/* Anzahl der direkten Kinder (-1 bei ungueltigem Index). */
ptrdiff_t FlatTree_GetChildCount(const FlatTree *tree, ptrdiff_t index);
/* Gibt die Anzahl aller Knoten zurueck. */
size_t FlatTree_GetSize(const FlatTree *tree);
/* true, wenn der Baum leer ist. */
bool FlatTree_IsEmpty(const FlatTree *tree);
/* true, wenn index die Wurzel ist. */
bool FlatTree_IsRoot(const FlatTree *tree, ptrdiff_t index);
/* true, wenn der Knoten keine Kinder hat. */
bool FlatTree_IsLeaf(const FlatTree *tree, ptrdiff_t index);
/* Entfernt alle Knoten, behaelt den Speicher. */
void FlatTree_Clear(FlatTree *tree);
/* Gibt den Speicher frei. */
void FlatTree_Free(FlatTree *tree);
 
/* ===================== BINARY TREE - int ===================== */
 
typedef struct BinaryTreeNode BinaryTreeNode;
 
struct BinaryTreeNode
{
    int value;
    BinaryTreeNode *parent;
    BinaryTreeNode *left;
    BinaryTreeNode *right;
};
 
typedef struct
{
    BinaryTreeNode *root;
    size_t size;
} BinaryTree;
 
/* Wird bei der Traversierung fuer jeden Wert aufgerufen (context ist frei waehlbar). */
typedef void (*BinaryTreeVisitFn)(int value, void *context);
 
/* Initialisiert einen leeren Baum. */
bool BinaryTree_Init(BinaryTree *tree);
/* Erzeugt einen einzelnen, noch nicht verbundenen Knoten (NULL bei Fehler). */
BinaryTreeNode *BinaryTree_CreateNode(int value);
/* Setzt node als Wurzel des leeren Baums (inkl. seiner Unterknoten). */
bool BinaryTree_SetRoot(BinaryTree *tree, BinaryTreeNode *node);
/* Haengt child als linkes Kind an parent (parent muss im Baum liegen, Platz muss frei sein). */
bool BinaryTree_SetLeft(BinaryTree *tree, BinaryTreeNode *parent, BinaryTreeNode *child);
/* Haengt child als rechtes Kind an parent. */
bool BinaryTree_SetRight(BinaryTree *tree, BinaryTreeNode *parent, BinaryTreeNode *child);
/* Gibt das linke Kind zurueck (NULL, wenn keines). */
BinaryTreeNode *BinaryTree_GetLeft(const BinaryTreeNode *node);
/* Gibt das rechte Kind zurueck (NULL, wenn keines). */
BinaryTreeNode *BinaryTree_GetRight(const BinaryTreeNode *node);
/* true, wenn der Wert irgendwo im Baum vorkommt. */
bool BinaryTree_Contains(const BinaryTree *tree, int value);
/* Gibt die Anzahl aller Knoten zurueck. */
size_t BinaryTree_Count(const BinaryTree *tree);
/* Gibt die Hoehe zurueck (leerer Baum = 0, nur Wurzel = 1). */
size_t BinaryTree_Height(const BinaryTree *tree);
/* true, wenn der Baum leer ist. */
bool BinaryTree_IsEmpty(const BinaryTree *tree);
/* Besucht alle Werte in der Reihenfolge Wurzel, links, rechts. */
void BinaryTree_Preorder(const BinaryTree *tree, BinaryTreeVisitFn visit, void *context);
/* Besucht alle Werte in der Reihenfolge links, Wurzel, rechts. */
void BinaryTree_Inorder(const BinaryTree *tree, BinaryTreeVisitFn visit, void *context);
/* Besucht alle Werte in der Reihenfolge links, rechts, Wurzel. */
void BinaryTree_Postorder(const BinaryTree *tree, BinaryTreeVisitFn visit, void *context);
/* Entfernt alle Knoten. */
void BinaryTree_Clear(BinaryTree *tree);
/* Gibt den ganzen Baum frei. */
void BinaryTree_Free(BinaryTree *tree);
 
/* ===================== BLOOM FILTER - int ===================== */
 
typedef struct
{
    unsigned char *bits;
    size_t bit_count;
    size_t hash_count;
    size_t item_count;
} BloomFilter;
 
/* Initialisiert den Filter mit bit_count Bits und hash_count Hashfunktionen (beide > 0). */
bool BloomFilter_Init(BloomFilter *filter, size_t bit_count, size_t hash_count);
/* Fuegt value hinzu. */
bool BloomFilter_Add(BloomFilter *filter, int value);
/* false = sicher nicht enthalten, true = vielleicht enthalten (Fehlalarme moeglich). */
bool BloomFilter_MightContain(const BloomFilter *filter, int value);
/* Gibt die Anzahl der Bits zurueck. */
size_t BloomFilter_GetBitCount(const BloomFilter *filter);
/* Gibt die Anzahl der Hashfunktionen zurueck. */
size_t BloomFilter_GetHashCount(const BloomFilter *filter);
/* Gibt die Anzahl der hinzugefuegten Elemente zurueck. */
size_t BloomFilter_GetItemCount(const BloomFilter *filter);
/* Setzt alle Bits zurueck. */
void BloomFilter_Clear(BloomFilter *filter);
/* Gibt den Speicher frei. */
void BloomFilter_Free(BloomFilter *filter);
 
/* ======================================================================
   Datentyp long  (Namensendung "Long")
   ====================================================================== */
 
/* ===================== DYNAMIC ARRAY - long ===================== */
 
typedef struct
{
    long *data;
    size_t count;
    size_t capacity;
    DsGrowth growth;
} DynamicArrayLong;
 
/* Initialisiert das Array (capacity darf 0 sein). */
bool DynamicArrayLong_Init(DynamicArrayLong *array, size_t capacity, DsGrowth growth);
/* Haengt value am Ende an. */
bool DynamicArrayLong_Push(DynamicArrayLong *array, long value);
/* Entfernt das letzte Element und liefert es in *value. */
bool DynamicArrayLong_Pop(DynamicArrayLong *array, long *value);
/* Fuegt value an Position index ein (0..count). */
bool DynamicArrayLong_Insert(DynamicArrayLong *array, size_t index, long value);
/* Entfernt das Element an Position index. */
bool DynamicArrayLong_Remove(DynamicArrayLong *array, size_t index);
/* Liest das Element an Position index nach *value. */
bool DynamicArrayLong_Get(const DynamicArrayLong *array, size_t index, long *value);
/* Ueberschreibt das Element an Position index. */
bool DynamicArrayLong_Set(DynamicArrayLong *array, size_t index, long value);
/* Gibt die Anzahl der Elemente zurueck. */
size_t DynamicArrayLong_GetCount(const DynamicArrayLong *array);
/* Gibt die aktuelle Kapazitaet zurueck. */
size_t DynamicArrayLong_GetCapacity(const DynamicArrayLong *array);
/* Entfernt alle Elemente, behaelt den Speicher. */
void DynamicArrayLong_Clear(DynamicArrayLong *array);
/* Gibt den Speicher frei. */
void DynamicArrayLong_Free(DynamicArrayLong *array);
 
/* ===================== LINKED LIST - long ===================== */
 
typedef struct LinkedListNodeLong
{
    long value;
    struct LinkedListNodeLong *next;
} LinkedListNodeLong;
 
typedef struct
{
    LinkedListNodeLong *head;
    LinkedListNodeLong *tail;
    size_t size;
} LinkedListLong;
 
/* Initialisiert eine leere Liste. */
void LinkedListLong_Init(LinkedListLong *list);
/* Fuegt value vorn ein (O(1)). */
bool LinkedListLong_PushFront(LinkedListLong *list, long value);
/* Fuegt value hinten ein (O(1) dank tail-Zeiger). */
bool LinkedListLong_PushBack(LinkedListLong *list, long value);
/* Fuegt value an Position index ein (0..size). */
bool LinkedListLong_Insert(LinkedListLong *list, size_t index, long value);
/* Entfernt das Element an Position index. */
bool LinkedListLong_Remove(LinkedListLong *list, size_t index);
/* Liest das Element an Position index nach *value. */
bool LinkedListLong_Get(const LinkedListLong *list, size_t index, long *value);
/* Ueberschreibt das Element an Position index. */
bool LinkedListLong_Set(LinkedListLong *list, size_t index, long value);
/* Index des ersten Elements mit diesem Wert, sonst -1. */
ptrdiff_t LinkedListLong_IndexOf(const LinkedListLong *list, long value);
/* true, wenn der Wert vorkommt. */
bool LinkedListLong_Contains(const LinkedListLong *list, long value);
/* Gibt die Anzahl der Elemente zurueck. */
size_t LinkedListLong_GetCount(const LinkedListLong *list);
/* Gibt alle Knoten frei, die Liste bleibt benutzbar. */
void LinkedListLong_Clear(LinkedListLong *list);
/* Gibt alle Knoten frei. */
void LinkedListLong_Free(LinkedListLong *list);
 
/* ===================== STACK - long ===================== */
 
typedef struct
{
    long *data;
    size_t count;
    size_t capacity;
    DsGrowth growth;
} StackLong;
 
/* Initialisiert den Stack (capacity darf 0 sein). */
bool StackLong_Init(StackLong *stack, size_t capacity, DsGrowth growth);
/* Legt value oben auf den Stack. */
bool StackLong_Push(StackLong *stack, long value);
/* Nimmt das oberste Element herunter und liefert es in *value. */
bool StackLong_Pop(StackLong *stack, long *value);
/* Liest das oberste Element, ohne es zu entfernen. */
bool StackLong_Peek(const StackLong *stack, long *value);
/* true, wenn der Stack leer ist. */
bool StackLong_IsEmpty(const StackLong *stack);
/* Gibt die Anzahl der Elemente zurueck. */
size_t StackLong_GetCount(const StackLong *stack);
/* Entfernt alle Elemente, behaelt den Speicher. */
void StackLong_Clear(StackLong *stack);
/* Gibt den Speicher frei. */
void StackLong_Free(StackLong *stack);
 
/* ===================== QUEUE (Ringpuffer, waechst bei Bedarf) - long ===================== */
 
typedef struct
{
    long *data;
    size_t front;
    size_t rear;
    size_t count;
    size_t capacity;
    DsGrowth growth;
} QueueLong;
 
/* Initialisiert die Queue (capacity darf 0 sein). */
bool QueueLong_Init(QueueLong *queue, size_t capacity, DsGrowth growth);
/* Haengt value hinten an, waechst bei Bedarf. */
bool QueueLong_Enqueue(QueueLong *queue, long value);
/* Entfernt das vorderste Element und liefert es in *value. */
bool QueueLong_Dequeue(QueueLong *queue, long *value);
/* Liest das vorderste Element, ohne es zu entfernen. */
bool QueueLong_Peek(const QueueLong *queue, long *value);
/* true, wenn die Queue leer ist. */
bool QueueLong_IsEmpty(const QueueLong *queue);
/* Gibt die Anzahl der Elemente zurueck. */
size_t QueueLong_GetCount(const QueueLong *queue);
/* Entfernt alle Elemente, behaelt den Speicher. */
void QueueLong_Clear(QueueLong *queue);
/* Gibt den Speicher frei. */
void QueueLong_Free(QueueLong *queue);
 
/* ===================== HASH TABLE (offene Adressierung, waechst automatisch) - long ===================== */
 
typedef struct
{
    long *keys;
    long *values;
    bool *used;
    size_t capacity;
    size_t count;
} HashTableLong;
 
/* Initialisiert die Tabelle (Mindestkapazitaet 8, Vergroesserung ab 75 % Fuellung). */
bool HashTableLong_Init(HashTableLong *table, size_t capacity);
/* Fuegt key/value ein oder ueberschreibt den Wert, wenn key schon existiert. */
bool HashTableLong_Insert(HashTableLong *table, long key, long value);
/* Liest den Wert zu key nach *value. */
bool HashTableLong_Get(const HashTableLong *table, long key, long *value);
/* Entfernt key (ohne andere Eintraege zu verlieren). */
bool HashTableLong_Remove(HashTableLong *table, long key);
/* true, wenn key vorhanden ist. */
bool HashTableLong_Contains(const HashTableLong *table, long key);
/* Gibt die Anzahl der Eintraege zurueck. */
size_t HashTableLong_GetCount(const HashTableLong *table);
/* Entfernt alle Eintraege, behaelt den Speicher. */
void HashTableLong_Clear(HashTableLong *table);
/* Gibt den Speicher frei. */
void HashTableLong_Free(HashTableLong *table);
 
/* ===================== HEAP (Min- oder Max-Heap) - long ===================== */
 
typedef struct
{
    long *data;
    size_t size;
    size_t capacity;
    HeapMode mode;
    DsGrowth growth;
} HeapLong;
 
/* Initialisiert den Heap (capacity darf 0 sein). Ersetzt den alten MaxHeap (mode = HEAP_MAX). */
bool HeapLong_Init(HeapLong *heap, size_t capacity, HeapMode mode, DsGrowth growth);
/* Fuegt value ein (O(log n)). */
bool HeapLong_Push(HeapLong *heap, long value);
/* Entfernt das oberste Element und liefert es in *value (O(log n)). */
bool HeapLong_Pop(HeapLong *heap, long *value);
/* Liest das oberste Element, ohne es zu entfernen. */
bool HeapLong_Peek(const HeapLong *heap, long *value);
/* true, wenn der Heap leer ist. */
bool HeapLong_IsEmpty(const HeapLong *heap);
/* Gibt die Anzahl der Elemente zurueck. */
size_t HeapLong_GetCount(const HeapLong *heap);
/* Entfernt alle Elemente, behaelt den Speicher. */
void HeapLong_Clear(HeapLong *heap);
/* Gibt den Speicher frei. */
void HeapLong_Free(HeapLong *heap);
 
/* ===================== PRIORITY QUEUE (stabil: gleiche Prioritaet = Einfuegereihenfolge) - long ===================== */
 
typedef struct
{
    long value;
    long priority;
    size_t order;
} PriorityQueueNodeLong;
 
typedef struct
{
    PriorityQueueNodeLong *data;
    size_t size;
    size_t capacity;
    size_t nextOrder;
    HeapMode mode;
    DsGrowth growth;
} PriorityQueueLong;
 
/* Initialisiert die Queue. HEAP_MIN = kleinste Zahl hat Vorrang, HEAP_MAX = groesste. */
bool PriorityQueueLong_Init(PriorityQueueLong *queue, size_t capacity, HeapMode mode, DsGrowth growth);
/* Fuegt value mit priority ein. */
bool PriorityQueueLong_Enqueue(PriorityQueueLong *queue, long value, long priority);
/* Entfernt das wichtigste Element (priority darf NULL sein). */
bool PriorityQueueLong_Dequeue(PriorityQueueLong *queue, long *value, long *priority);
/* Liest das wichtigste Element ohne Entfernen (priority darf NULL sein). */
bool PriorityQueueLong_Peek(const PriorityQueueLong *queue, long *value, long *priority);
/* true, wenn die Queue leer ist. */
bool PriorityQueueLong_IsEmpty(const PriorityQueueLong *queue);
/* Gibt die Anzahl der Elemente zurueck. */
size_t PriorityQueueLong_GetCount(const PriorityQueueLong *queue);
/* Entfernt alle Elemente, behaelt den Speicher. */
void PriorityQueueLong_Clear(PriorityQueueLong *queue);
/* Gibt den Speicher frei. */
void PriorityQueueLong_Free(PriorityQueueLong *queue);
 
/* ===================== HASH SET - long ===================== */
 
typedef struct
{
    HashTableLong table;
} HashSetLong;
 
/* Initialisiert die Menge. */
bool HashSetLong_Init(HashSetLong *set, size_t capacity);
/* Fuegt value ein. false, wenn schon vorhanden oder bei Fehler. */
bool HashSetLong_Insert(HashSetLong *set, long value);
/* true, wenn value enthalten ist. */
bool HashSetLong_Contains(const HashSetLong *set, long value);
/* Entfernt value. false, wenn nicht vorhanden. */
bool HashSetLong_Remove(HashSetLong *set, long value);
/* Gibt die Anzahl der Elemente zurueck. */
size_t HashSetLong_GetCount(const HashSetLong *set);
/* Entfernt alle Elemente. */
void HashSetLong_Clear(HashSetLong *set);
/* Gibt den Speicher frei. */
void HashSetLong_Free(HashSetLong *set);
 
/* ===================== DOUBLY LINKED LIST - long ===================== */
 
typedef struct DoublyLinkedListNodeLong
{
    long value;
    struct DoublyLinkedListNodeLong *prev;
    struct DoublyLinkedListNodeLong *next;
} DoublyLinkedListNodeLong;
 
typedef struct
{
    DoublyLinkedListNodeLong *head;
    DoublyLinkedListNodeLong *tail;
    size_t size;
} DoublyLinkedListLong;
 
/* Initialisiert eine leere Liste. */
void DoublyLinkedListLong_Init(DoublyLinkedListLong *list);
/* Fuegt value vorn ein. */
bool DoublyLinkedListLong_PushFront(DoublyLinkedListLong *list, long value);
/* Fuegt value hinten ein. */
bool DoublyLinkedListLong_PushBack(DoublyLinkedListLong *list, long value);
/* Fuegt value an Position index ein (0..size). */
bool DoublyLinkedListLong_Insert(DoublyLinkedListLong *list, size_t index, long value);
/* Entfernt das Element an Position index. */
bool DoublyLinkedListLong_Remove(DoublyLinkedListLong *list, size_t index);
/* Ueberschreibt das Element an Position index. */
bool DoublyLinkedListLong_Set(DoublyLinkedListLong *list, size_t index, long value);
/* Liest das Element an Position index nach *value. */
bool DoublyLinkedListLong_Get(const DoublyLinkedListLong *list, size_t index, long *value);
/* Index des ersten Elements mit diesem Wert, sonst -1. */
ptrdiff_t DoublyLinkedListLong_IndexOf(const DoublyLinkedListLong *list, long value);
/* true, wenn der Wert vorkommt. */
bool DoublyLinkedListLong_Contains(const DoublyLinkedListLong *list, long value);
/* Gibt die Anzahl der Elemente zurueck. */
size_t DoublyLinkedListLong_GetCount(const DoublyLinkedListLong *list);
/* Gibt alle Knoten frei, die Liste bleibt benutzbar. */
void DoublyLinkedListLong_Clear(DoublyLinkedListLong *list);
/* Gibt alle Knoten frei. */
void DoublyLinkedListLong_Free(DoublyLinkedListLong *list);
 
/* ===================== RING BUFFER (feste Kapazitaet) - long ===================== */
 
typedef struct
{
    long *data;
    size_t head;
    size_t tail;
    size_t count;
    size_t capacity;
} RingBufferLong;
 
/* Initialisiert den Puffer (capacity muss > 0 sein). */
bool RingBufferLong_Init(RingBufferLong *buffer, size_t capacity);
/* Schreibt value ans Ende. false, wenn der Puffer voll ist. */
bool RingBufferLong_Write(RingBufferLong *buffer, long value);
/* Liest und entfernt das aelteste Element. */
bool RingBufferLong_Read(RingBufferLong *buffer, long *value);
/* Liest das aelteste Element ohne Entfernen. */
bool RingBufferLong_Peek(const RingBufferLong *buffer, long *value);
/* true, wenn der Puffer leer ist. */
bool RingBufferLong_IsEmpty(const RingBufferLong *buffer);
/* true, wenn der Puffer voll ist. */
bool RingBufferLong_IsFull(const RingBufferLong *buffer);
/* Gibt die Anzahl der Elemente zurueck. */
size_t RingBufferLong_GetCount(const RingBufferLong *buffer);
/* Gibt die feste Kapazitaet zurueck. */
size_t RingBufferLong_GetCapacity(const RingBufferLong *buffer);
/* Leert den Puffer. */
void RingBufferLong_Clear(RingBufferLong *buffer);
/* Gibt den Speicher frei. */
void RingBufferLong_Free(RingBufferLong *buffer);
 
/* ===================== DEQUE (feste Kapazitaet) - long ===================== */
 
typedef struct
{
    long *data;
    size_t front;
    size_t rear;
    size_t count;
    size_t capacity;
} DequeLong;
 
/* Initialisiert die Deque (capacity muss > 0 sein). */
bool DequeLong_Init(DequeLong *deque, size_t capacity);
/* Fuegt value vorn ein. false, wenn voll. */
bool DequeLong_PushFront(DequeLong *deque, long value);
/* Fuegt value hinten ein. false, wenn voll. */
bool DequeLong_PushBack(DequeLong *deque, long value);
/* Entfernt das vordere Element und liefert es in *value. */
bool DequeLong_PopFront(DequeLong *deque, long *value);
/* Entfernt das hintere Element und liefert es in *value. */
bool DequeLong_PopBack(DequeLong *deque, long *value);
/* Liest das vordere Element ohne Entfernen. */
bool DequeLong_PeekFront(const DequeLong *deque, long *value);
/* Liest das hintere Element ohne Entfernen. */
bool DequeLong_PeekBack(const DequeLong *deque, long *value);
/* true, wenn die Deque leer ist. */
bool DequeLong_IsEmpty(const DequeLong *deque);
/* true, wenn die Deque voll ist. */
bool DequeLong_IsFull(const DequeLong *deque);
/* Gibt die Anzahl der Elemente zurueck. */
size_t DequeLong_GetCount(const DequeLong *deque);
/* Leert die Deque. */
void DequeLong_Clear(DequeLong *deque);
/* Gibt den Speicher frei. */
void DequeLong_Free(DequeLong *deque);
 
/* ===================== TREE (Zeiger-basiert, beliebig viele Kinder) - long ===================== */
 
typedef struct TreeNodeLong
{
    long value;
    struct TreeNodeLong *parent;
    struct TreeNodeLong **children;
    size_t childCount;
    size_t childCapacity;
} TreeNodeLong;
 
typedef struct
{
    TreeNodeLong *root;
    size_t size;
} TreeLong;
 
/* Initialisiert einen leeren Baum. */
void TreeLong_Init(TreeLong *tree);
/* Fuegt ein Kind unter parent ein und gibt den neuen Knoten zurueck (NULL bei Fehler).
   parent == NULL erzeugt die Wurzel (nur im leeren Baum). */
TreeNodeLong *TreeLong_AddChild(TreeLong *tree, TreeNodeLong *parent, long value);
/* Entfernt node samt Unterbaum. */
bool TreeLong_Remove(TreeLong *tree, TreeNodeLong *node);
/* Sucht den ersten Knoten mit diesem Wert (Tiefensuche), sonst NULL. */
TreeNodeLong *TreeLong_Find(const TreeLong *tree, long value);
/* Gibt den Elternknoten zurueck (NULL bei der Wurzel). */
TreeNodeLong *TreeLong_GetParent(const TreeNodeLong *node);
/* Gibt das Kind an Position index zurueck, sonst NULL. */
TreeNodeLong *TreeLong_GetChild(const TreeNodeLong *node, size_t index);
/* Gibt die Anzahl der direkten Kinder zurueck. */
size_t TreeLong_GetChildCount(const TreeNodeLong *node);
/* Gibt die Gesamtzahl aller Knoten zurueck. */
size_t TreeLong_GetSize(const TreeLong *tree);
/* true, wenn der Baum leer ist. */
bool TreeLong_IsEmpty(const TreeLong *tree);
/* true, wenn node die Wurzel ist (keinen Elternknoten hat). */
bool TreeLong_IsRoot(const TreeNodeLong *node);
/* true, wenn node keine Kinder hat. */
bool TreeLong_IsLeaf(const TreeNodeLong *node);
/* Entfernt alle Knoten. */
void TreeLong_Clear(TreeLong *tree);
/* Gibt den ganzen Baum frei. */
void TreeLong_Free(TreeLong *tree);
 
/* ===================== FLAT TREE (Knoten in einem Array) - long ===================== */
 
typedef struct
{
    long value;
    ptrdiff_t parentIndex;
    ptrdiff_t firstChildIndex;
    ptrdiff_t lastChildIndex;
    ptrdiff_t nextSiblingIndex;
} FlatTreeNodeLong;
 
typedef struct
{
    FlatTreeNodeLong *nodes;
    size_t size;
    size_t capacity;
    ptrdiff_t rootIndex;
} FlatTreeLong;
 
/* Initialisiert einen leeren Baum. */
void FlatTreeLong_Init(FlatTreeLong *tree);
/* Fuegt einen Knoten ein und gibt seinen Index zurueck (-1 bei Fehler).
   parentIndex == FLATTREE_NONE erzeugt die Wurzel (nur im leeren Baum). */
ptrdiff_t FlatTreeLong_AddNode(FlatTreeLong *tree, ptrdiff_t parentIndex, long value);
/* Entfernt den Knoten samt Unterbaum. ACHTUNG: Indizes anderer Knoten koennen sich aendern. */
bool FlatTreeLong_Remove(FlatTreeLong *tree, ptrdiff_t index);
/* Index des ersten Knotens mit diesem Wert, sonst -1. */
ptrdiff_t FlatTreeLong_Find(const FlatTreeLong *tree, long value);
/* Index des Elternknotens, sonst -1. */
ptrdiff_t FlatTreeLong_GetParent(const FlatTreeLong *tree, ptrdiff_t index);
/* Index des ersten Kindes, sonst -1. */
ptrdiff_t FlatTreeLong_GetFirstChild(const FlatTreeLong *tree, ptrdiff_t index);
/* Index des naechsten Geschwisters, sonst -1. */
ptrdiff_t FlatTreeLong_GetNextSibling(const FlatTreeLong *tree, ptrdiff_t index);
/* Anzahl der direkten Kinder (-1 bei ungueltigem Index). */
ptrdiff_t FlatTreeLong_GetChildCount(const FlatTreeLong *tree, ptrdiff_t index);
/* Gibt die Anzahl aller Knoten zurueck. */
size_t FlatTreeLong_GetSize(const FlatTreeLong *tree);
/* true, wenn der Baum leer ist. */
bool FlatTreeLong_IsEmpty(const FlatTreeLong *tree);
/* true, wenn index die Wurzel ist. */
bool FlatTreeLong_IsRoot(const FlatTreeLong *tree, ptrdiff_t index);
/* true, wenn der Knoten keine Kinder hat. */
bool FlatTreeLong_IsLeaf(const FlatTreeLong *tree, ptrdiff_t index);
/* Entfernt alle Knoten, behaelt den Speicher. */
void FlatTreeLong_Clear(FlatTreeLong *tree);
/* Gibt den Speicher frei. */
void FlatTreeLong_Free(FlatTreeLong *tree);
 
/* ===================== BINARY TREE - long ===================== */
 
typedef struct BinaryTreeNodeLong BinaryTreeNodeLong;
 
struct BinaryTreeNodeLong
{
    long value;
    BinaryTreeNodeLong *parent;
    BinaryTreeNodeLong *left;
    BinaryTreeNodeLong *right;
};
 
typedef struct
{
    BinaryTreeNodeLong *root;
    size_t size;
} BinaryTreeLong;
 
/* Wird bei der Traversierung fuer jeden Wert aufgerufen (context ist frei waehlbar). */
typedef void (*BinaryTreeVisitFnLong)(long value, void *context);
 
/* Initialisiert einen leeren Baum. */
bool BinaryTreeLong_Init(BinaryTreeLong *tree);
/* Erzeugt einen einzelnen, noch nicht verbundenen Knoten (NULL bei Fehler). */
BinaryTreeNodeLong *BinaryTreeLong_CreateNode(long value);
/* Setzt node als Wurzel des leeren Baums (inkl. seiner Unterknoten). */
bool BinaryTreeLong_SetRoot(BinaryTreeLong *tree, BinaryTreeNodeLong *node);
/* Haengt child als linkes Kind an parent (parent muss im Baum liegen, Platz muss frei sein). */
bool BinaryTreeLong_SetLeft(BinaryTreeLong *tree, BinaryTreeNodeLong *parent, BinaryTreeNodeLong *child);
/* Haengt child als rechtes Kind an parent. */
bool BinaryTreeLong_SetRight(BinaryTreeLong *tree, BinaryTreeNodeLong *parent, BinaryTreeNodeLong *child);
/* Gibt das linke Kind zurueck (NULL, wenn keines). */
BinaryTreeNodeLong *BinaryTreeLong_GetLeft(const BinaryTreeNodeLong *node);
/* Gibt das rechte Kind zurueck (NULL, wenn keines). */
BinaryTreeNodeLong *BinaryTreeLong_GetRight(const BinaryTreeNodeLong *node);
/* true, wenn der Wert irgendwo im Baum vorkommt. */
bool BinaryTreeLong_Contains(const BinaryTreeLong *tree, long value);
/* Gibt die Anzahl aller Knoten zurueck. */
size_t BinaryTreeLong_Count(const BinaryTreeLong *tree);
/* Gibt die Hoehe zurueck (leerer Baum = 0, nur Wurzel = 1). */
size_t BinaryTreeLong_Height(const BinaryTreeLong *tree);
/* true, wenn der Baum leer ist. */
bool BinaryTreeLong_IsEmpty(const BinaryTreeLong *tree);
/* Besucht alle Werte in der Reihenfolge Wurzel, links, rechts. */
void BinaryTreeLong_Preorder(const BinaryTreeLong *tree, BinaryTreeVisitFnLong visit, void *context);
/* Besucht alle Werte in der Reihenfolge links, Wurzel, rechts. */
void BinaryTreeLong_Inorder(const BinaryTreeLong *tree, BinaryTreeVisitFnLong visit, void *context);
/* Besucht alle Werte in der Reihenfolge links, rechts, Wurzel. */
void BinaryTreeLong_Postorder(const BinaryTreeLong *tree, BinaryTreeVisitFnLong visit, void *context);
/* Entfernt alle Knoten. */
void BinaryTreeLong_Clear(BinaryTreeLong *tree);
/* Gibt den ganzen Baum frei. */
void BinaryTreeLong_Free(BinaryTreeLong *tree);
 
/* ===================== BLOOM FILTER - long ===================== */
 
typedef struct
{
    unsigned char *bits;
    size_t bit_count;
    size_t hash_count;
    size_t item_count;
} BloomFilterLong;
 
/* Initialisiert den Filter mit bit_count Bits und hash_count Hashfunktionen (beide > 0). */
bool BloomFilterLong_Init(BloomFilterLong *filter, size_t bit_count, size_t hash_count);
/* Fuegt value hinzu. */
bool BloomFilterLong_Add(BloomFilterLong *filter, long value);
/* false = sicher nicht enthalten, true = vielleicht enthalten (Fehlalarme moeglich). */
bool BloomFilterLong_MightContain(const BloomFilterLong *filter, long value);
/* Gibt die Anzahl der Bits zurueck. */
size_t BloomFilterLong_GetBitCount(const BloomFilterLong *filter);
/* Gibt die Anzahl der Hashfunktionen zurueck. */
size_t BloomFilterLong_GetHashCount(const BloomFilterLong *filter);
/* Gibt die Anzahl der hinzugefuegten Elemente zurueck. */
size_t BloomFilterLong_GetItemCount(const BloomFilterLong *filter);
/* Setzt alle Bits zurueck. */
void BloomFilterLong_Clear(BloomFilterLong *filter);
/* Gibt den Speicher frei. */
void BloomFilterLong_Free(BloomFilterLong *filter);
 
/* ======================================================================
   Datentyp float  (Namensendung "Float")
   ====================================================================== */
 
/* ===================== DYNAMIC ARRAY - float ===================== */
 
typedef struct
{
    float *data;
    size_t count;
    size_t capacity;
    DsGrowth growth;
} DynamicArrayFloat;
 
/* Initialisiert das Array (capacity darf 0 sein). */
bool DynamicArrayFloat_Init(DynamicArrayFloat *array, size_t capacity, DsGrowth growth);
/* Haengt value am Ende an. */
bool DynamicArrayFloat_Push(DynamicArrayFloat *array, float value);
/* Entfernt das letzte Element und liefert es in *value. */
bool DynamicArrayFloat_Pop(DynamicArrayFloat *array, float *value);
/* Fuegt value an Position index ein (0..count). */
bool DynamicArrayFloat_Insert(DynamicArrayFloat *array, size_t index, float value);
/* Entfernt das Element an Position index. */
bool DynamicArrayFloat_Remove(DynamicArrayFloat *array, size_t index);
/* Liest das Element an Position index nach *value. */
bool DynamicArrayFloat_Get(const DynamicArrayFloat *array, size_t index, float *value);
/* Ueberschreibt das Element an Position index. */
bool DynamicArrayFloat_Set(DynamicArrayFloat *array, size_t index, float value);
/* Gibt die Anzahl der Elemente zurueck. */
size_t DynamicArrayFloat_GetCount(const DynamicArrayFloat *array);
/* Gibt die aktuelle Kapazitaet zurueck. */
size_t DynamicArrayFloat_GetCapacity(const DynamicArrayFloat *array);
/* Entfernt alle Elemente, behaelt den Speicher. */
void DynamicArrayFloat_Clear(DynamicArrayFloat *array);
/* Gibt den Speicher frei. */
void DynamicArrayFloat_Free(DynamicArrayFloat *array);
 
/* ===================== LINKED LIST - float ===================== */
 
typedef struct LinkedListNodeFloat
{
    float value;
    struct LinkedListNodeFloat *next;
} LinkedListNodeFloat;
 
typedef struct
{
    LinkedListNodeFloat *head;
    LinkedListNodeFloat *tail;
    size_t size;
} LinkedListFloat;
 
/* Initialisiert eine leere Liste. */
void LinkedListFloat_Init(LinkedListFloat *list);
/* Fuegt value vorn ein (O(1)). */
bool LinkedListFloat_PushFront(LinkedListFloat *list, float value);
/* Fuegt value hinten ein (O(1) dank tail-Zeiger). */
bool LinkedListFloat_PushBack(LinkedListFloat *list, float value);
/* Fuegt value an Position index ein (0..size). */
bool LinkedListFloat_Insert(LinkedListFloat *list, size_t index, float value);
/* Entfernt das Element an Position index. */
bool LinkedListFloat_Remove(LinkedListFloat *list, size_t index);
/* Liest das Element an Position index nach *value. */
bool LinkedListFloat_Get(const LinkedListFloat *list, size_t index, float *value);
/* Ueberschreibt das Element an Position index. */
bool LinkedListFloat_Set(LinkedListFloat *list, size_t index, float value);
/* Index des ersten Elements mit diesem Wert, sonst -1. */
ptrdiff_t LinkedListFloat_IndexOf(const LinkedListFloat *list, float value);
/* true, wenn der Wert vorkommt. */
bool LinkedListFloat_Contains(const LinkedListFloat *list, float value);
/* Gibt die Anzahl der Elemente zurueck. */
size_t LinkedListFloat_GetCount(const LinkedListFloat *list);
/* Gibt alle Knoten frei, die Liste bleibt benutzbar. */
void LinkedListFloat_Clear(LinkedListFloat *list);
/* Gibt alle Knoten frei. */
void LinkedListFloat_Free(LinkedListFloat *list);
 
/* ===================== STACK - float ===================== */
 
typedef struct
{
    float *data;
    size_t count;
    size_t capacity;
    DsGrowth growth;
} StackFloat;
 
/* Initialisiert den Stack (capacity darf 0 sein). */
bool StackFloat_Init(StackFloat *stack, size_t capacity, DsGrowth growth);
/* Legt value oben auf den Stack. */
bool StackFloat_Push(StackFloat *stack, float value);
/* Nimmt das oberste Element herunter und liefert es in *value. */
bool StackFloat_Pop(StackFloat *stack, float *value);
/* Liest das oberste Element, ohne es zu entfernen. */
bool StackFloat_Peek(const StackFloat *stack, float *value);
/* true, wenn der Stack leer ist. */
bool StackFloat_IsEmpty(const StackFloat *stack);
/* Gibt die Anzahl der Elemente zurueck. */
size_t StackFloat_GetCount(const StackFloat *stack);
/* Entfernt alle Elemente, behaelt den Speicher. */
void StackFloat_Clear(StackFloat *stack);
/* Gibt den Speicher frei. */
void StackFloat_Free(StackFloat *stack);
 
/* ===================== QUEUE (Ringpuffer, waechst bei Bedarf) - float ===================== */
 
typedef struct
{
    float *data;
    size_t front;
    size_t rear;
    size_t count;
    size_t capacity;
    DsGrowth growth;
} QueueFloat;
 
/* Initialisiert die Queue (capacity darf 0 sein). */
bool QueueFloat_Init(QueueFloat *queue, size_t capacity, DsGrowth growth);
/* Haengt value hinten an, waechst bei Bedarf. */
bool QueueFloat_Enqueue(QueueFloat *queue, float value);
/* Entfernt das vorderste Element und liefert es in *value. */
bool QueueFloat_Dequeue(QueueFloat *queue, float *value);
/* Liest das vorderste Element, ohne es zu entfernen. */
bool QueueFloat_Peek(const QueueFloat *queue, float *value);
/* true, wenn die Queue leer ist. */
bool QueueFloat_IsEmpty(const QueueFloat *queue);
/* Gibt die Anzahl der Elemente zurueck. */
size_t QueueFloat_GetCount(const QueueFloat *queue);
/* Entfernt alle Elemente, behaelt den Speicher. */
void QueueFloat_Clear(QueueFloat *queue);
/* Gibt den Speicher frei. */
void QueueFloat_Free(QueueFloat *queue);
 
/* ===================== HEAP (Min- oder Max-Heap) - float ===================== */
 
typedef struct
{
    float *data;
    size_t size;
    size_t capacity;
    HeapMode mode;
    DsGrowth growth;
} HeapFloat;
 
/* Initialisiert den Heap (capacity darf 0 sein). Ersetzt den alten MaxHeap (mode = HEAP_MAX). */
bool HeapFloat_Init(HeapFloat *heap, size_t capacity, HeapMode mode, DsGrowth growth);
/* Fuegt value ein (O(log n)). */
bool HeapFloat_Push(HeapFloat *heap, float value);
/* Entfernt das oberste Element und liefert es in *value (O(log n)). */
bool HeapFloat_Pop(HeapFloat *heap, float *value);
/* Liest das oberste Element, ohne es zu entfernen. */
bool HeapFloat_Peek(const HeapFloat *heap, float *value);
/* true, wenn der Heap leer ist. */
bool HeapFloat_IsEmpty(const HeapFloat *heap);
/* Gibt die Anzahl der Elemente zurueck. */
size_t HeapFloat_GetCount(const HeapFloat *heap);
/* Entfernt alle Elemente, behaelt den Speicher. */
void HeapFloat_Clear(HeapFloat *heap);
/* Gibt den Speicher frei. */
void HeapFloat_Free(HeapFloat *heap);
 
/* ===================== PRIORITY QUEUE (stabil: gleiche Prioritaet = Einfuegereihenfolge) - float ===================== */
 
typedef struct
{
    float value;
    float priority;
    size_t order;
} PriorityQueueNodeFloat;
 
typedef struct
{
    PriorityQueueNodeFloat *data;
    size_t size;
    size_t capacity;
    size_t nextOrder;
    HeapMode mode;
    DsGrowth growth;
} PriorityQueueFloat;
 
/* Initialisiert die Queue. HEAP_MIN = kleinste Zahl hat Vorrang, HEAP_MAX = groesste. */
bool PriorityQueueFloat_Init(PriorityQueueFloat *queue, size_t capacity, HeapMode mode, DsGrowth growth);
/* Fuegt value mit priority ein. */
bool PriorityQueueFloat_Enqueue(PriorityQueueFloat *queue, float value, float priority);
/* Entfernt das wichtigste Element (priority darf NULL sein). */
bool PriorityQueueFloat_Dequeue(PriorityQueueFloat *queue, float *value, float *priority);
/* Liest das wichtigste Element ohne Entfernen (priority darf NULL sein). */
bool PriorityQueueFloat_Peek(const PriorityQueueFloat *queue, float *value, float *priority);
/* true, wenn die Queue leer ist. */
bool PriorityQueueFloat_IsEmpty(const PriorityQueueFloat *queue);
/* Gibt die Anzahl der Elemente zurueck. */
size_t PriorityQueueFloat_GetCount(const PriorityQueueFloat *queue);
/* Entfernt alle Elemente, behaelt den Speicher. */
void PriorityQueueFloat_Clear(PriorityQueueFloat *queue);
/* Gibt den Speicher frei. */
void PriorityQueueFloat_Free(PriorityQueueFloat *queue);
 
/* ===================== DOUBLY LINKED LIST - float ===================== */
 
typedef struct DoublyLinkedListNodeFloat
{
    float value;
    struct DoublyLinkedListNodeFloat *prev;
    struct DoublyLinkedListNodeFloat *next;
} DoublyLinkedListNodeFloat;
 
typedef struct
{
    DoublyLinkedListNodeFloat *head;
    DoublyLinkedListNodeFloat *tail;
    size_t size;
} DoublyLinkedListFloat;
 
/* Initialisiert eine leere Liste. */
void DoublyLinkedListFloat_Init(DoublyLinkedListFloat *list);
/* Fuegt value vorn ein. */
bool DoublyLinkedListFloat_PushFront(DoublyLinkedListFloat *list, float value);
/* Fuegt value hinten ein. */
bool DoublyLinkedListFloat_PushBack(DoublyLinkedListFloat *list, float value);
/* Fuegt value an Position index ein (0..size). */
bool DoublyLinkedListFloat_Insert(DoublyLinkedListFloat *list, size_t index, float value);
/* Entfernt das Element an Position index. */
bool DoublyLinkedListFloat_Remove(DoublyLinkedListFloat *list, size_t index);
/* Ueberschreibt das Element an Position index. */
bool DoublyLinkedListFloat_Set(DoublyLinkedListFloat *list, size_t index, float value);
/* Liest das Element an Position index nach *value. */
bool DoublyLinkedListFloat_Get(const DoublyLinkedListFloat *list, size_t index, float *value);
/* Index des ersten Elements mit diesem Wert, sonst -1. */
ptrdiff_t DoublyLinkedListFloat_IndexOf(const DoublyLinkedListFloat *list, float value);
/* true, wenn der Wert vorkommt. */
bool DoublyLinkedListFloat_Contains(const DoublyLinkedListFloat *list, float value);
/* Gibt die Anzahl der Elemente zurueck. */
size_t DoublyLinkedListFloat_GetCount(const DoublyLinkedListFloat *list);
/* Gibt alle Knoten frei, die Liste bleibt benutzbar. */
void DoublyLinkedListFloat_Clear(DoublyLinkedListFloat *list);
/* Gibt alle Knoten frei. */
void DoublyLinkedListFloat_Free(DoublyLinkedListFloat *list);
 
/* ===================== RING BUFFER (feste Kapazitaet) - float ===================== */
 
typedef struct
{
    float *data;
    size_t head;
    size_t tail;
    size_t count;
    size_t capacity;
} RingBufferFloat;
 
/* Initialisiert den Puffer (capacity muss > 0 sein). */
bool RingBufferFloat_Init(RingBufferFloat *buffer, size_t capacity);
/* Schreibt value ans Ende. false, wenn der Puffer voll ist. */
bool RingBufferFloat_Write(RingBufferFloat *buffer, float value);
/* Liest und entfernt das aelteste Element. */
bool RingBufferFloat_Read(RingBufferFloat *buffer, float *value);
/* Liest das aelteste Element ohne Entfernen. */
bool RingBufferFloat_Peek(const RingBufferFloat *buffer, float *value);
/* true, wenn der Puffer leer ist. */
bool RingBufferFloat_IsEmpty(const RingBufferFloat *buffer);
/* true, wenn der Puffer voll ist. */
bool RingBufferFloat_IsFull(const RingBufferFloat *buffer);
/* Gibt die Anzahl der Elemente zurueck. */
size_t RingBufferFloat_GetCount(const RingBufferFloat *buffer);
/* Gibt die feste Kapazitaet zurueck. */
size_t RingBufferFloat_GetCapacity(const RingBufferFloat *buffer);
/* Leert den Puffer. */
void RingBufferFloat_Clear(RingBufferFloat *buffer);
/* Gibt den Speicher frei. */
void RingBufferFloat_Free(RingBufferFloat *buffer);
 
/* ===================== DEQUE (feste Kapazitaet) - float ===================== */
 
typedef struct
{
    float *data;
    size_t front;
    size_t rear;
    size_t count;
    size_t capacity;
} DequeFloat;
 
/* Initialisiert die Deque (capacity muss > 0 sein). */
bool DequeFloat_Init(DequeFloat *deque, size_t capacity);
/* Fuegt value vorn ein. false, wenn voll. */
bool DequeFloat_PushFront(DequeFloat *deque, float value);
/* Fuegt value hinten ein. false, wenn voll. */
bool DequeFloat_PushBack(DequeFloat *deque, float value);
/* Entfernt das vordere Element und liefert es in *value. */
bool DequeFloat_PopFront(DequeFloat *deque, float *value);
/* Entfernt das hintere Element und liefert es in *value. */
bool DequeFloat_PopBack(DequeFloat *deque, float *value);
/* Liest das vordere Element ohne Entfernen. */
bool DequeFloat_PeekFront(const DequeFloat *deque, float *value);
/* Liest das hintere Element ohne Entfernen. */
bool DequeFloat_PeekBack(const DequeFloat *deque, float *value);
/* true, wenn die Deque leer ist. */
bool DequeFloat_IsEmpty(const DequeFloat *deque);
/* true, wenn die Deque voll ist. */
bool DequeFloat_IsFull(const DequeFloat *deque);
/* Gibt die Anzahl der Elemente zurueck. */
size_t DequeFloat_GetCount(const DequeFloat *deque);
/* Leert die Deque. */
void DequeFloat_Clear(DequeFloat *deque);
/* Gibt den Speicher frei. */
void DequeFloat_Free(DequeFloat *deque);
 
/* ===================== TREE (Zeiger-basiert, beliebig viele Kinder) - float ===================== */
 
typedef struct TreeNodeFloat
{
    float value;
    struct TreeNodeFloat *parent;
    struct TreeNodeFloat **children;
    size_t childCount;
    size_t childCapacity;
} TreeNodeFloat;
 
typedef struct
{
    TreeNodeFloat *root;
    size_t size;
} TreeFloat;
 
/* Initialisiert einen leeren Baum. */
void TreeFloat_Init(TreeFloat *tree);
/* Fuegt ein Kind unter parent ein und gibt den neuen Knoten zurueck (NULL bei Fehler).
   parent == NULL erzeugt die Wurzel (nur im leeren Baum). */
TreeNodeFloat *TreeFloat_AddChild(TreeFloat *tree, TreeNodeFloat *parent, float value);
/* Entfernt node samt Unterbaum. */
bool TreeFloat_Remove(TreeFloat *tree, TreeNodeFloat *node);
/* Sucht den ersten Knoten mit diesem Wert (Tiefensuche), sonst NULL. */
TreeNodeFloat *TreeFloat_Find(const TreeFloat *tree, float value);
/* Gibt den Elternknoten zurueck (NULL bei der Wurzel). */
TreeNodeFloat *TreeFloat_GetParent(const TreeNodeFloat *node);
/* Gibt das Kind an Position index zurueck, sonst NULL. */
TreeNodeFloat *TreeFloat_GetChild(const TreeNodeFloat *node, size_t index);
/* Gibt die Anzahl der direkten Kinder zurueck. */
size_t TreeFloat_GetChildCount(const TreeNodeFloat *node);
/* Gibt die Gesamtzahl aller Knoten zurueck. */
size_t TreeFloat_GetSize(const TreeFloat *tree);
/* true, wenn der Baum leer ist. */
bool TreeFloat_IsEmpty(const TreeFloat *tree);
/* true, wenn node die Wurzel ist (keinen Elternknoten hat). */
bool TreeFloat_IsRoot(const TreeNodeFloat *node);
/* true, wenn node keine Kinder hat. */
bool TreeFloat_IsLeaf(const TreeNodeFloat *node);
/* Entfernt alle Knoten. */
void TreeFloat_Clear(TreeFloat *tree);
/* Gibt den ganzen Baum frei. */
void TreeFloat_Free(TreeFloat *tree);
 
/* ===================== FLAT TREE (Knoten in einem Array) - float ===================== */
 
typedef struct
{
    float value;
    ptrdiff_t parentIndex;
    ptrdiff_t firstChildIndex;
    ptrdiff_t lastChildIndex;
    ptrdiff_t nextSiblingIndex;
} FlatTreeNodeFloat;
 
typedef struct
{
    FlatTreeNodeFloat *nodes;
    size_t size;
    size_t capacity;
    ptrdiff_t rootIndex;
} FlatTreeFloat;
 
/* Initialisiert einen leeren Baum. */
void FlatTreeFloat_Init(FlatTreeFloat *tree);
/* Fuegt einen Knoten ein und gibt seinen Index zurueck (-1 bei Fehler).
   parentIndex == FLATTREE_NONE erzeugt die Wurzel (nur im leeren Baum). */
ptrdiff_t FlatTreeFloat_AddNode(FlatTreeFloat *tree, ptrdiff_t parentIndex, float value);
/* Entfernt den Knoten samt Unterbaum. ACHTUNG: Indizes anderer Knoten koennen sich aendern. */
bool FlatTreeFloat_Remove(FlatTreeFloat *tree, ptrdiff_t index);
/* Index des ersten Knotens mit diesem Wert, sonst -1. */
ptrdiff_t FlatTreeFloat_Find(const FlatTreeFloat *tree, float value);
/* Index des Elternknotens, sonst -1. */
ptrdiff_t FlatTreeFloat_GetParent(const FlatTreeFloat *tree, ptrdiff_t index);
/* Index des ersten Kindes, sonst -1. */
ptrdiff_t FlatTreeFloat_GetFirstChild(const FlatTreeFloat *tree, ptrdiff_t index);
/* Index des naechsten Geschwisters, sonst -1. */
ptrdiff_t FlatTreeFloat_GetNextSibling(const FlatTreeFloat *tree, ptrdiff_t index);
/* Anzahl der direkten Kinder (-1 bei ungueltigem Index). */
ptrdiff_t FlatTreeFloat_GetChildCount(const FlatTreeFloat *tree, ptrdiff_t index);
/* Gibt die Anzahl aller Knoten zurueck. */
size_t FlatTreeFloat_GetSize(const FlatTreeFloat *tree);
/* true, wenn der Baum leer ist. */
bool FlatTreeFloat_IsEmpty(const FlatTreeFloat *tree);
/* true, wenn index die Wurzel ist. */
bool FlatTreeFloat_IsRoot(const FlatTreeFloat *tree, ptrdiff_t index);
/* true, wenn der Knoten keine Kinder hat. */
bool FlatTreeFloat_IsLeaf(const FlatTreeFloat *tree, ptrdiff_t index);
/* Entfernt alle Knoten, behaelt den Speicher. */
void FlatTreeFloat_Clear(FlatTreeFloat *tree);
/* Gibt den Speicher frei. */
void FlatTreeFloat_Free(FlatTreeFloat *tree);
 
/* ===================== BINARY TREE - float ===================== */
 
typedef struct BinaryTreeNodeFloat BinaryTreeNodeFloat;
 
struct BinaryTreeNodeFloat
{
    float value;
    BinaryTreeNodeFloat *parent;
    BinaryTreeNodeFloat *left;
    BinaryTreeNodeFloat *right;
};
 
typedef struct
{
    BinaryTreeNodeFloat *root;
    size_t size;
} BinaryTreeFloat;
 
/* Wird bei der Traversierung fuer jeden Wert aufgerufen (context ist frei waehlbar). */
typedef void (*BinaryTreeVisitFnFloat)(float value, void *context);
 
/* Initialisiert einen leeren Baum. */
bool BinaryTreeFloat_Init(BinaryTreeFloat *tree);
/* Erzeugt einen einzelnen, noch nicht verbundenen Knoten (NULL bei Fehler). */
BinaryTreeNodeFloat *BinaryTreeFloat_CreateNode(float value);
/* Setzt node als Wurzel des leeren Baums (inkl. seiner Unterknoten). */
bool BinaryTreeFloat_SetRoot(BinaryTreeFloat *tree, BinaryTreeNodeFloat *node);
/* Haengt child als linkes Kind an parent (parent muss im Baum liegen, Platz muss frei sein). */
bool BinaryTreeFloat_SetLeft(BinaryTreeFloat *tree, BinaryTreeNodeFloat *parent, BinaryTreeNodeFloat *child);
/* Haengt child als rechtes Kind an parent. */
bool BinaryTreeFloat_SetRight(BinaryTreeFloat *tree, BinaryTreeNodeFloat *parent, BinaryTreeNodeFloat *child);
/* Gibt das linke Kind zurueck (NULL, wenn keines). */
BinaryTreeNodeFloat *BinaryTreeFloat_GetLeft(const BinaryTreeNodeFloat *node);
/* Gibt das rechte Kind zurueck (NULL, wenn keines). */
BinaryTreeNodeFloat *BinaryTreeFloat_GetRight(const BinaryTreeNodeFloat *node);
/* true, wenn der Wert irgendwo im Baum vorkommt. */
bool BinaryTreeFloat_Contains(const BinaryTreeFloat *tree, float value);
/* Gibt die Anzahl aller Knoten zurueck. */
size_t BinaryTreeFloat_Count(const BinaryTreeFloat *tree);
/* Gibt die Hoehe zurueck (leerer Baum = 0, nur Wurzel = 1). */
size_t BinaryTreeFloat_Height(const BinaryTreeFloat *tree);
/* true, wenn der Baum leer ist. */
bool BinaryTreeFloat_IsEmpty(const BinaryTreeFloat *tree);
/* Besucht alle Werte in der Reihenfolge Wurzel, links, rechts. */
void BinaryTreeFloat_Preorder(const BinaryTreeFloat *tree, BinaryTreeVisitFnFloat visit, void *context);
/* Besucht alle Werte in der Reihenfolge links, Wurzel, rechts. */
void BinaryTreeFloat_Inorder(const BinaryTreeFloat *tree, BinaryTreeVisitFnFloat visit, void *context);
/* Besucht alle Werte in der Reihenfolge links, rechts, Wurzel. */
void BinaryTreeFloat_Postorder(const BinaryTreeFloat *tree, BinaryTreeVisitFnFloat visit, void *context);
/* Entfernt alle Knoten. */
void BinaryTreeFloat_Clear(BinaryTreeFloat *tree);
/* Gibt den ganzen Baum frei. */
void BinaryTreeFloat_Free(BinaryTreeFloat *tree);
 
/* ======================================================================
   Datentyp double  (Namensendung "Double")
   ====================================================================== */
 
/* ===================== DYNAMIC ARRAY - double ===================== */
 
typedef struct
{
    double *data;
    size_t count;
    size_t capacity;
    DsGrowth growth;
} DynamicArrayDouble;
 
/* Initialisiert das Array (capacity darf 0 sein). */
bool DynamicArrayDouble_Init(DynamicArrayDouble *array, size_t capacity, DsGrowth growth);
/* Haengt value am Ende an. */
bool DynamicArrayDouble_Push(DynamicArrayDouble *array, double value);
/* Entfernt das letzte Element und liefert es in *value. */
bool DynamicArrayDouble_Pop(DynamicArrayDouble *array, double *value);
/* Fuegt value an Position index ein (0..count). */
bool DynamicArrayDouble_Insert(DynamicArrayDouble *array, size_t index, double value);
/* Entfernt das Element an Position index. */
bool DynamicArrayDouble_Remove(DynamicArrayDouble *array, size_t index);
/* Liest das Element an Position index nach *value. */
bool DynamicArrayDouble_Get(const DynamicArrayDouble *array, size_t index, double *value);
/* Ueberschreibt das Element an Position index. */
bool DynamicArrayDouble_Set(DynamicArrayDouble *array, size_t index, double value);
/* Gibt die Anzahl der Elemente zurueck. */
size_t DynamicArrayDouble_GetCount(const DynamicArrayDouble *array);
/* Gibt die aktuelle Kapazitaet zurueck. */
size_t DynamicArrayDouble_GetCapacity(const DynamicArrayDouble *array);
/* Entfernt alle Elemente, behaelt den Speicher. */
void DynamicArrayDouble_Clear(DynamicArrayDouble *array);
/* Gibt den Speicher frei. */
void DynamicArrayDouble_Free(DynamicArrayDouble *array);
 
/* ===================== LINKED LIST - double ===================== */
 
typedef struct LinkedListNodeDouble
{
    double value;
    struct LinkedListNodeDouble *next;
} LinkedListNodeDouble;
 
typedef struct
{
    LinkedListNodeDouble *head;
    LinkedListNodeDouble *tail;
    size_t size;
} LinkedListDouble;
 
/* Initialisiert eine leere Liste. */
void LinkedListDouble_Init(LinkedListDouble *list);
/* Fuegt value vorn ein (O(1)). */
bool LinkedListDouble_PushFront(LinkedListDouble *list, double value);
/* Fuegt value hinten ein (O(1) dank tail-Zeiger). */
bool LinkedListDouble_PushBack(LinkedListDouble *list, double value);
/* Fuegt value an Position index ein (0..size). */
bool LinkedListDouble_Insert(LinkedListDouble *list, size_t index, double value);
/* Entfernt das Element an Position index. */
bool LinkedListDouble_Remove(LinkedListDouble *list, size_t index);
/* Liest das Element an Position index nach *value. */
bool LinkedListDouble_Get(const LinkedListDouble *list, size_t index, double *value);
/* Ueberschreibt das Element an Position index. */
bool LinkedListDouble_Set(LinkedListDouble *list, size_t index, double value);
/* Index des ersten Elements mit diesem Wert, sonst -1. */
ptrdiff_t LinkedListDouble_IndexOf(const LinkedListDouble *list, double value);
/* true, wenn der Wert vorkommt. */
bool LinkedListDouble_Contains(const LinkedListDouble *list, double value);
/* Gibt die Anzahl der Elemente zurueck. */
size_t LinkedListDouble_GetCount(const LinkedListDouble *list);
/* Gibt alle Knoten frei, die Liste bleibt benutzbar. */
void LinkedListDouble_Clear(LinkedListDouble *list);
/* Gibt alle Knoten frei. */
void LinkedListDouble_Free(LinkedListDouble *list);
 
/* ===================== STACK - double ===================== */
 
typedef struct
{
    double *data;
    size_t count;
    size_t capacity;
    DsGrowth growth;
} StackDouble;
 
/* Initialisiert den Stack (capacity darf 0 sein). */
bool StackDouble_Init(StackDouble *stack, size_t capacity, DsGrowth growth);
/* Legt value oben auf den Stack. */
bool StackDouble_Push(StackDouble *stack, double value);
/* Nimmt das oberste Element herunter und liefert es in *value. */
bool StackDouble_Pop(StackDouble *stack, double *value);
/* Liest das oberste Element, ohne es zu entfernen. */
bool StackDouble_Peek(const StackDouble *stack, double *value);
/* true, wenn der Stack leer ist. */
bool StackDouble_IsEmpty(const StackDouble *stack);
/* Gibt die Anzahl der Elemente zurueck. */
size_t StackDouble_GetCount(const StackDouble *stack);
/* Entfernt alle Elemente, behaelt den Speicher. */
void StackDouble_Clear(StackDouble *stack);
/* Gibt den Speicher frei. */
void StackDouble_Free(StackDouble *stack);
 
/* ===================== QUEUE (Ringpuffer, waechst bei Bedarf) - double ===================== */
 
typedef struct
{
    double *data;
    size_t front;
    size_t rear;
    size_t count;
    size_t capacity;
    DsGrowth growth;
} QueueDouble;
 
/* Initialisiert die Queue (capacity darf 0 sein). */
bool QueueDouble_Init(QueueDouble *queue, size_t capacity, DsGrowth growth);
/* Haengt value hinten an, waechst bei Bedarf. */
bool QueueDouble_Enqueue(QueueDouble *queue, double value);
/* Entfernt das vorderste Element und liefert es in *value. */
bool QueueDouble_Dequeue(QueueDouble *queue, double *value);
/* Liest das vorderste Element, ohne es zu entfernen. */
bool QueueDouble_Peek(const QueueDouble *queue, double *value);
/* true, wenn die Queue leer ist. */
bool QueueDouble_IsEmpty(const QueueDouble *queue);
/* Gibt die Anzahl der Elemente zurueck. */
size_t QueueDouble_GetCount(const QueueDouble *queue);
/* Entfernt alle Elemente, behaelt den Speicher. */
void QueueDouble_Clear(QueueDouble *queue);
/* Gibt den Speicher frei. */
void QueueDouble_Free(QueueDouble *queue);
 
/* ===================== HEAP (Min- oder Max-Heap) - double ===================== */
 
typedef struct
{
    double *data;
    size_t size;
    size_t capacity;
    HeapMode mode;
    DsGrowth growth;
} HeapDouble;
 
/* Initialisiert den Heap (capacity darf 0 sein). Ersetzt den alten MaxHeap (mode = HEAP_MAX). */
bool HeapDouble_Init(HeapDouble *heap, size_t capacity, HeapMode mode, DsGrowth growth);
/* Fuegt value ein (O(log n)). */
bool HeapDouble_Push(HeapDouble *heap, double value);
/* Entfernt das oberste Element und liefert es in *value (O(log n)). */
bool HeapDouble_Pop(HeapDouble *heap, double *value);
/* Liest das oberste Element, ohne es zu entfernen. */
bool HeapDouble_Peek(const HeapDouble *heap, double *value);
/* true, wenn der Heap leer ist. */
bool HeapDouble_IsEmpty(const HeapDouble *heap);
/* Gibt die Anzahl der Elemente zurueck. */
size_t HeapDouble_GetCount(const HeapDouble *heap);
/* Entfernt alle Elemente, behaelt den Speicher. */
void HeapDouble_Clear(HeapDouble *heap);
/* Gibt den Speicher frei. */
void HeapDouble_Free(HeapDouble *heap);
 
/* ===================== PRIORITY QUEUE (stabil: gleiche Prioritaet = Einfuegereihenfolge) - double ===================== */
 
typedef struct
{
    double value;
    double priority;
    size_t order;
} PriorityQueueNodeDouble;
 
typedef struct
{
    PriorityQueueNodeDouble *data;
    size_t size;
    size_t capacity;
    size_t nextOrder;
    HeapMode mode;
    DsGrowth growth;
} PriorityQueueDouble;
 
/* Initialisiert die Queue. HEAP_MIN = kleinste Zahl hat Vorrang, HEAP_MAX = groesste. */
bool PriorityQueueDouble_Init(PriorityQueueDouble *queue, size_t capacity, HeapMode mode, DsGrowth growth);
/* Fuegt value mit priority ein. */
bool PriorityQueueDouble_Enqueue(PriorityQueueDouble *queue, double value, double priority);
/* Entfernt das wichtigste Element (priority darf NULL sein). */
bool PriorityQueueDouble_Dequeue(PriorityQueueDouble *queue, double *value, double *priority);
/* Liest das wichtigste Element ohne Entfernen (priority darf NULL sein). */
bool PriorityQueueDouble_Peek(const PriorityQueueDouble *queue, double *value, double *priority);
/* true, wenn die Queue leer ist. */
bool PriorityQueueDouble_IsEmpty(const PriorityQueueDouble *queue);
/* Gibt die Anzahl der Elemente zurueck. */
size_t PriorityQueueDouble_GetCount(const PriorityQueueDouble *queue);
/* Entfernt alle Elemente, behaelt den Speicher. */
void PriorityQueueDouble_Clear(PriorityQueueDouble *queue);
/* Gibt den Speicher frei. */
void PriorityQueueDouble_Free(PriorityQueueDouble *queue);
 
/* ===================== DOUBLY LINKED LIST - double ===================== */
 
typedef struct DoublyLinkedListNodeDouble
{
    double value;
    struct DoublyLinkedListNodeDouble *prev;
    struct DoublyLinkedListNodeDouble *next;
} DoublyLinkedListNodeDouble;
 
typedef struct
{
    DoublyLinkedListNodeDouble *head;
    DoublyLinkedListNodeDouble *tail;
    size_t size;
} DoublyLinkedListDouble;
 
/* Initialisiert eine leere Liste. */
void DoublyLinkedListDouble_Init(DoublyLinkedListDouble *list);
/* Fuegt value vorn ein. */
bool DoublyLinkedListDouble_PushFront(DoublyLinkedListDouble *list, double value);
/* Fuegt value hinten ein. */
bool DoublyLinkedListDouble_PushBack(DoublyLinkedListDouble *list, double value);
/* Fuegt value an Position index ein (0..size). */
bool DoublyLinkedListDouble_Insert(DoublyLinkedListDouble *list, size_t index, double value);
/* Entfernt das Element an Position index. */
bool DoublyLinkedListDouble_Remove(DoublyLinkedListDouble *list, size_t index);
/* Ueberschreibt das Element an Position index. */
bool DoublyLinkedListDouble_Set(DoublyLinkedListDouble *list, size_t index, double value);
/* Liest das Element an Position index nach *value. */
bool DoublyLinkedListDouble_Get(const DoublyLinkedListDouble *list, size_t index, double *value);
/* Index des ersten Elements mit diesem Wert, sonst -1. */
ptrdiff_t DoublyLinkedListDouble_IndexOf(const DoublyLinkedListDouble *list, double value);
/* true, wenn der Wert vorkommt. */
bool DoublyLinkedListDouble_Contains(const DoublyLinkedListDouble *list, double value);
/* Gibt die Anzahl der Elemente zurueck. */
size_t DoublyLinkedListDouble_GetCount(const DoublyLinkedListDouble *list);
/* Gibt alle Knoten frei, die Liste bleibt benutzbar. */
void DoublyLinkedListDouble_Clear(DoublyLinkedListDouble *list);
/* Gibt alle Knoten frei. */
void DoublyLinkedListDouble_Free(DoublyLinkedListDouble *list);
 
/* ===================== RING BUFFER (feste Kapazitaet) - double ===================== */
 
typedef struct
{
    double *data;
    size_t head;
    size_t tail;
    size_t count;
    size_t capacity;
} RingBufferDouble;
 
/* Initialisiert den Puffer (capacity muss > 0 sein). */
bool RingBufferDouble_Init(RingBufferDouble *buffer, size_t capacity);
/* Schreibt value ans Ende. false, wenn der Puffer voll ist. */
bool RingBufferDouble_Write(RingBufferDouble *buffer, double value);
/* Liest und entfernt das aelteste Element. */
bool RingBufferDouble_Read(RingBufferDouble *buffer, double *value);
/* Liest das aelteste Element ohne Entfernen. */
bool RingBufferDouble_Peek(const RingBufferDouble *buffer, double *value);
/* true, wenn der Puffer leer ist. */
bool RingBufferDouble_IsEmpty(const RingBufferDouble *buffer);
/* true, wenn der Puffer voll ist. */
bool RingBufferDouble_IsFull(const RingBufferDouble *buffer);
/* Gibt die Anzahl der Elemente zurueck. */
size_t RingBufferDouble_GetCount(const RingBufferDouble *buffer);
/* Gibt die feste Kapazitaet zurueck. */
size_t RingBufferDouble_GetCapacity(const RingBufferDouble *buffer);
/* Leert den Puffer. */
void RingBufferDouble_Clear(RingBufferDouble *buffer);
/* Gibt den Speicher frei. */
void RingBufferDouble_Free(RingBufferDouble *buffer);
 
/* ===================== DEQUE (feste Kapazitaet) - double ===================== */
 
typedef struct
{
    double *data;
    size_t front;
    size_t rear;
    size_t count;
    size_t capacity;
} DequeDouble;
 
/* Initialisiert die Deque (capacity muss > 0 sein). */
bool DequeDouble_Init(DequeDouble *deque, size_t capacity);
/* Fuegt value vorn ein. false, wenn voll. */
bool DequeDouble_PushFront(DequeDouble *deque, double value);
/* Fuegt value hinten ein. false, wenn voll. */
bool DequeDouble_PushBack(DequeDouble *deque, double value);
/* Entfernt das vordere Element und liefert es in *value. */
bool DequeDouble_PopFront(DequeDouble *deque, double *value);
/* Entfernt das hintere Element und liefert es in *value. */
bool DequeDouble_PopBack(DequeDouble *deque, double *value);
/* Liest das vordere Element ohne Entfernen. */
bool DequeDouble_PeekFront(const DequeDouble *deque, double *value);
/* Liest das hintere Element ohne Entfernen. */
bool DequeDouble_PeekBack(const DequeDouble *deque, double *value);
/* true, wenn die Deque leer ist. */
bool DequeDouble_IsEmpty(const DequeDouble *deque);
/* true, wenn die Deque voll ist. */
bool DequeDouble_IsFull(const DequeDouble *deque);
/* Gibt die Anzahl der Elemente zurueck. */
size_t DequeDouble_GetCount(const DequeDouble *deque);
/* Leert die Deque. */
void DequeDouble_Clear(DequeDouble *deque);
/* Gibt den Speicher frei. */
void DequeDouble_Free(DequeDouble *deque);
 
/* ===================== TREE (Zeiger-basiert, beliebig viele Kinder) - double ===================== */
 
typedef struct TreeNodeDouble
{
    double value;
    struct TreeNodeDouble *parent;
    struct TreeNodeDouble **children;
    size_t childCount;
    size_t childCapacity;
} TreeNodeDouble;
 
typedef struct
{
    TreeNodeDouble *root;
    size_t size;
} TreeDouble;
 
/* Initialisiert einen leeren Baum. */
void TreeDouble_Init(TreeDouble *tree);
/* Fuegt ein Kind unter parent ein und gibt den neuen Knoten zurueck (NULL bei Fehler).
   parent == NULL erzeugt die Wurzel (nur im leeren Baum). */
TreeNodeDouble *TreeDouble_AddChild(TreeDouble *tree, TreeNodeDouble *parent, double value);
/* Entfernt node samt Unterbaum. */
bool TreeDouble_Remove(TreeDouble *tree, TreeNodeDouble *node);
/* Sucht den ersten Knoten mit diesem Wert (Tiefensuche), sonst NULL. */
TreeNodeDouble *TreeDouble_Find(const TreeDouble *tree, double value);
/* Gibt den Elternknoten zurueck (NULL bei der Wurzel). */
TreeNodeDouble *TreeDouble_GetParent(const TreeNodeDouble *node);
/* Gibt das Kind an Position index zurueck, sonst NULL. */
TreeNodeDouble *TreeDouble_GetChild(const TreeNodeDouble *node, size_t index);
/* Gibt die Anzahl der direkten Kinder zurueck. */
size_t TreeDouble_GetChildCount(const TreeNodeDouble *node);
/* Gibt die Gesamtzahl aller Knoten zurueck. */
size_t TreeDouble_GetSize(const TreeDouble *tree);
/* true, wenn der Baum leer ist. */
bool TreeDouble_IsEmpty(const TreeDouble *tree);
/* true, wenn node die Wurzel ist (keinen Elternknoten hat). */
bool TreeDouble_IsRoot(const TreeNodeDouble *node);
/* true, wenn node keine Kinder hat. */
bool TreeDouble_IsLeaf(const TreeNodeDouble *node);
/* Entfernt alle Knoten. */
void TreeDouble_Clear(TreeDouble *tree);
/* Gibt den ganzen Baum frei. */
void TreeDouble_Free(TreeDouble *tree);
 
/* ===================== FLAT TREE (Knoten in einem Array) - double ===================== */
 
typedef struct
{
    double value;
    ptrdiff_t parentIndex;
    ptrdiff_t firstChildIndex;
    ptrdiff_t lastChildIndex;
    ptrdiff_t nextSiblingIndex;
} FlatTreeNodeDouble;
 
typedef struct
{
    FlatTreeNodeDouble *nodes;
    size_t size;
    size_t capacity;
    ptrdiff_t rootIndex;
} FlatTreeDouble;
 
/* Initialisiert einen leeren Baum. */
void FlatTreeDouble_Init(FlatTreeDouble *tree);
/* Fuegt einen Knoten ein und gibt seinen Index zurueck (-1 bei Fehler).
   parentIndex == FLATTREE_NONE erzeugt die Wurzel (nur im leeren Baum). */
ptrdiff_t FlatTreeDouble_AddNode(FlatTreeDouble *tree, ptrdiff_t parentIndex, double value);
/* Entfernt den Knoten samt Unterbaum. ACHTUNG: Indizes anderer Knoten koennen sich aendern. */
bool FlatTreeDouble_Remove(FlatTreeDouble *tree, ptrdiff_t index);
/* Index des ersten Knotens mit diesem Wert, sonst -1. */
ptrdiff_t FlatTreeDouble_Find(const FlatTreeDouble *tree, double value);
/* Index des Elternknotens, sonst -1. */
ptrdiff_t FlatTreeDouble_GetParent(const FlatTreeDouble *tree, ptrdiff_t index);
/* Index des ersten Kindes, sonst -1. */
ptrdiff_t FlatTreeDouble_GetFirstChild(const FlatTreeDouble *tree, ptrdiff_t index);
/* Index des naechsten Geschwisters, sonst -1. */
ptrdiff_t FlatTreeDouble_GetNextSibling(const FlatTreeDouble *tree, ptrdiff_t index);
/* Anzahl der direkten Kinder (-1 bei ungueltigem Index). */
ptrdiff_t FlatTreeDouble_GetChildCount(const FlatTreeDouble *tree, ptrdiff_t index);
/* Gibt die Anzahl aller Knoten zurueck. */
size_t FlatTreeDouble_GetSize(const FlatTreeDouble *tree);
/* true, wenn der Baum leer ist. */
bool FlatTreeDouble_IsEmpty(const FlatTreeDouble *tree);
/* true, wenn index die Wurzel ist. */
bool FlatTreeDouble_IsRoot(const FlatTreeDouble *tree, ptrdiff_t index);
/* true, wenn der Knoten keine Kinder hat. */
bool FlatTreeDouble_IsLeaf(const FlatTreeDouble *tree, ptrdiff_t index);
/* Entfernt alle Knoten, behaelt den Speicher. */
void FlatTreeDouble_Clear(FlatTreeDouble *tree);
/* Gibt den Speicher frei. */
void FlatTreeDouble_Free(FlatTreeDouble *tree);
 
/* ===================== BINARY TREE - double ===================== */
 
typedef struct BinaryTreeNodeDouble BinaryTreeNodeDouble;
 
struct BinaryTreeNodeDouble
{
    double value;
    BinaryTreeNodeDouble *parent;
    BinaryTreeNodeDouble *left;
    BinaryTreeNodeDouble *right;
};
 
typedef struct
{
    BinaryTreeNodeDouble *root;
    size_t size;
} BinaryTreeDouble;
 
/* Wird bei der Traversierung fuer jeden Wert aufgerufen (context ist frei waehlbar). */
typedef void (*BinaryTreeVisitFnDouble)(double value, void *context);
 
/* Initialisiert einen leeren Baum. */
bool BinaryTreeDouble_Init(BinaryTreeDouble *tree);
/* Erzeugt einen einzelnen, noch nicht verbundenen Knoten (NULL bei Fehler). */
BinaryTreeNodeDouble *BinaryTreeDouble_CreateNode(double value);
/* Setzt node als Wurzel des leeren Baums (inkl. seiner Unterknoten). */
bool BinaryTreeDouble_SetRoot(BinaryTreeDouble *tree, BinaryTreeNodeDouble *node);
/* Haengt child als linkes Kind an parent (parent muss im Baum liegen, Platz muss frei sein). */
bool BinaryTreeDouble_SetLeft(BinaryTreeDouble *tree, BinaryTreeNodeDouble *parent, BinaryTreeNodeDouble *child);
/* Haengt child als rechtes Kind an parent. */
bool BinaryTreeDouble_SetRight(BinaryTreeDouble *tree, BinaryTreeNodeDouble *parent, BinaryTreeNodeDouble *child);
/* Gibt das linke Kind zurueck (NULL, wenn keines). */
BinaryTreeNodeDouble *BinaryTreeDouble_GetLeft(const BinaryTreeNodeDouble *node);
/* Gibt das rechte Kind zurueck (NULL, wenn keines). */
BinaryTreeNodeDouble *BinaryTreeDouble_GetRight(const BinaryTreeNodeDouble *node);
/* true, wenn der Wert irgendwo im Baum vorkommt. */
bool BinaryTreeDouble_Contains(const BinaryTreeDouble *tree, double value);
/* Gibt die Anzahl aller Knoten zurueck. */
size_t BinaryTreeDouble_Count(const BinaryTreeDouble *tree);
/* Gibt die Hoehe zurueck (leerer Baum = 0, nur Wurzel = 1). */
size_t BinaryTreeDouble_Height(const BinaryTreeDouble *tree);
/* true, wenn der Baum leer ist. */
bool BinaryTreeDouble_IsEmpty(const BinaryTreeDouble *tree);
/* Besucht alle Werte in der Reihenfolge Wurzel, links, rechts. */
void BinaryTreeDouble_Preorder(const BinaryTreeDouble *tree, BinaryTreeVisitFnDouble visit, void *context);
/* Besucht alle Werte in der Reihenfolge links, Wurzel, rechts. */
void BinaryTreeDouble_Inorder(const BinaryTreeDouble *tree, BinaryTreeVisitFnDouble visit, void *context);
/* Besucht alle Werte in der Reihenfolge links, rechts, Wurzel. */
void BinaryTreeDouble_Postorder(const BinaryTreeDouble *tree, BinaryTreeVisitFnDouble visit, void *context);
/* Entfernt alle Knoten. */
void BinaryTreeDouble_Clear(BinaryTreeDouble *tree);
/* Gibt den ganzen Baum frei. */
void BinaryTreeDouble_Free(BinaryTreeDouble *tree);
 
#ifdef __cplusplus
}
#endif
 
#endif