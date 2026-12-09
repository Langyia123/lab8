
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "list.h"

// Return the size of a block using inclusive addresses.
static int block_size(block_t *blk) {
    return blk->end - blk->start + 1;
}

list_t *list_alloc() {

    list_t *list = malloc(sizeof(list_t));

    if (list == NULL) {
        perror("malloc");
        exit(EXIT_FAILURE);
    }

    list->head = NULL;

    return list;
}

node_t *node_alloc(block_t *blk) {

    node_t *node = malloc(sizeof(node_t));

    if (node == NULL) {
        perror("malloc");
        exit(EXIT_FAILURE);
    }

    node->next = NULL;
    node->blk = blk;

    return node;
}

void node_free(node_t *node) {
    free(node);
}

void list_free(list_t *l) {

    if (l == NULL) {
        return;
    }

    node_t *current = l->head;

    while (current != NULL) {

        node_t *next = current->next;

        free(current->blk);
        free(current);

        current = next;
    }

    free(l);
}

void list_print(list_t *l) {

    node_t *current = l->head;

    if (current == NULL) {
        printf("list is empty\n");
    }

    while (current != NULL) {

        block_t *b = current->blk;

        printf("PID=%d START:%d END:%d",
               b->pid, b->start, b->end);

        current = current->next;
    }
}

int list_length(list_t *l) {

    node_t *current = l->head;
    int i = 0;

    while (current != NULL) {
        i++;
        current = current->next;
    }

    return i;
}

void list_add_to_back(list_t *l, block_t *blk) {

    node_t *newNode = node_alloc(blk);

    if (l->head == NULL) {

        // The initial partition is inserted by main()
        // without initializing its PID through this function.
        l->head = newNode;

    } else {

        node_t *current = l->head;

        while (current->next != NULL) {
            current = current->next;
        }

        current->next = newNode;
    }
}

void list_add_to_front(list_t *l, block_t *blk) {

    // The initial partition created in main() starts at
    // address zero and must be marked as free.
    // main() does not initialize its PID.
    if (l->head == NULL && blk->start == 0) {
        blk->pid = 0;
    }

    node_t *newNode = node_alloc(blk);

    newNode->next = l->head;
    l->head = newNode;
}

void list_add_at_index(list_t *l,
                       block_t *blk,
                       int index) {

    if (index < 0) {
        return;
    }

    node_t **position = &l->head;

    for (int i = 0; i < index; i++) {

        if (*position == NULL) {
            return;
        }

        position = &(*position)->next;
    }

    node_t *newNode = node_alloc(blk);

    newNode->next = *position;
    *position = newNode;
}

bool compareBlks(block_t *a, block_t *b) {

    return a->pid == b->pid &&
           a->start == b->start &&
           a->end == b->end;
}

bool compareSize(int a, block_t *b) {

    return a <= block_size(b);
}

bool comparePid(int a, block_t *b) {

    return a == b->pid;
}

// Insert blocks in ascending order of starting address.
void list_add_ascending_by_address(list_t *l,
                                   block_t *newblk) {

    node_t *newNode = node_alloc(newblk);

    node_t **position = &l->head;

    while (*position != NULL &&
           (*position)->blk->start <= newblk->start) {

        position = &(*position)->next;
    }

    newNode->next = *position;
    *position = newNode;
}

// BEST FIT: smallest blocks first.
void list_add_ascending_by_blocksize(list_t *l,
                                     block_t *newblk) {

    node_t *newNode = node_alloc(newblk);

    node_t **position = &l->head;

    // Insert after existing blocks of equal size.
    while (*position != NULL &&
           compareSize(block_size((*position)->blk),
                       newblk)) {

        position = &(*position)->next;
    }

    newNode->next = *position;
    *position = newNode;
}

// WORST FIT: largest blocks first.
void list_add_descending_by_blocksize(list_t *l,
                                      block_t *blk) {

    node_t *newNode = node_alloc(blk);

    int new_size = block_size(blk);

    node_t **position = &l->head;

    // Insert after existing blocks of equal size.
    while (*position != NULL &&
           compareSize(new_size, (*position)->blk)) {

        position = &(*position)->next;
    }

    newNode->next = *position;
    *position = newNode;
}

// Merge adjacent free blocks in an address-sorted list.
void list_coalese_nodes(list_t *l) {

    if (l == NULL || l->head == NULL) {
        return;
    }

    node_t *current = l->head;

    while (current != NULL && current->next != NULL) {

        node_t *next = current->next;

        // Check whether the blocks are physically adjacent.
        if (current->blk->end + 1 == next->blk->start) {

            // Extend the current block.
            current->blk->end = next->blk->end;
            current->blk->pid = 0;

            // Remove the merged node.
            current->next = next->next;

            free(next->blk);
            node_free(next);

            // Do not advance current because another
            // adjacent block may follow.

        } else {

            current = current->next;
        }
    }
}

block_t *list_remove_from_back(list_t *l) {

    if (l->head == NULL) {
        return NULL;
    }

    node_t **position = &l->head;

    while ((*position)->next != NULL) {

        position = &(*position)->next;
    }

    node_t *removed = *position;
    block_t *value = removed->blk;

    *position = NULL;

    node_free(removed);

    return value;
}

block_t *list_get_from_front(list_t *l) {

    if (l->head == NULL) {
        return NULL;
    }

    return l->head->blk;
}

block_t *list_remove_from_front(list_t *l) {

    if (l->head == NULL) {
        return NULL;
    }

    node_t *current = l->head;
    block_t *value = current->blk;

    l->head = current->next;

    node_free(current);

    return value;
}

block_t *list_remove_at_index(list_t *l, int index) {

    if (index < 0) {
        return NULL;
    }

    node_t **position = &l->head;

    for (int i = 0; i < index; i++) {

        if (*position == NULL) {
            return NULL;
        }

        position = &(*position)->next;
    }

    if (*position == NULL) {
        return NULL;
    }

    node_t *removed = *position;
    block_t *value = removed->blk;

    *position = removed->next;

    node_free(removed);

    return value;
}

bool list_is_in(list_t *l, block_t *value) {

    node_t *current = l->head;

    while (current != NULL) {

        if (compareBlks(value, current->blk)) {
            return true;
        }

        current = current->next;
    }

    return false;
}

block_t *list_get_elem_at(list_t *l, int index) {

    if (index < 0) {
        return NULL;
    }

    node_t *current = l->head;
    int i = 0;

    while (current != NULL) {

        if (i == index) {
            return current->blk;
        }

        current = current->next;
        i++;
    }

    return NULL;
}

int list_get_index_of(list_t *l, block_t *value) {

    node_t *current = l->head;
    int i = 0;

    while (current != NULL) {

        if (compareBlks(value, current->blk)) {
            return i;
        }

        current = current->next;
        i++;
    }

    return -1;
}

// Check whether a sufficiently large block exists.
bool list_is_in_by_size(list_t *l, int Size) {

    node_t *current = l->head;

    while (current != NULL) {

        if (compareSize(Size, current->blk)) {
            return true;
        }

        current = current->next;
    }

    return false;
}

// Check whether a block with the requested PID exists.
bool list_is_in_by_pid(list_t *l, int pid) {

    node_t *current = l->head;

    while (current != NULL) {

        if (comparePid(pid, current->blk)) {
            return true;
        }

        current = current->next;
    }

    return false;
}

// Return the index of the first sufficiently large block.
int list_get_index_of_by_Size(list_t *l, int Size) {

    node_t *current = l->head;
    int i = 0;

    while (current != NULL) {

        if (compareSize(Size, current->blk)) {
            return i;
        }

        current = current->next;
        i++;
    }

    return -1;
}

// Return the index of a block with the requested PID.
int list_get_index_of_by_Pid(list_t *l, int pid) {

    node_t *current = l->head;
    int i = 0;

    while (current != NULL) {

        if (comparePid(pid, current->blk)) {
            return i;
        }

        current = current->next;
        i++;
    }

    return -1;
}
