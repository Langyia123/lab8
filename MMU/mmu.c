
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <string.h>
#include "list.h"
#include "util.h"

static int current_policy = 1;

void TOUPPER(char *arr) {
    for (int i = 0; arr[i] != '\0'; i++) {
        arr[i] = toupper((unsigned char)arr[i]);
    }
}

void get_input(char *args[], int input[][2],
               int *n, int *size, int *policy) {

    FILE *input_file = fopen(args[1], "r");

    if (!input_file) {
        fprintf(stderr, "Error: Invalid filepath\n");
        fflush(stdout);
        exit(0);
    }

    parse_file(input_file, input, n, size);

    fclose(input_file);

    TOUPPER(args[2]);

    if ((strcmp(args[2], "-F") == 0) ||
        (strcmp(args[2], "-FIFO") == 0)) {

        *policy = 1;

    } else if ((strcmp(args[2], "-B") == 0) ||
               (strcmp(args[2], "-BESTFIT") == 0)) {

        *policy = 2;

    } else if ((strcmp(args[2], "-W") == 0) ||
               (strcmp(args[2], "-WORSTFIT") == 0)) {

        *policy = 3;

    } else {
        printf("usage: ./mmu <input file> -{F | B | W }  \n"
               "(F=FIFO | B=BESTFIT | W-WORSTFIT)\n");
        exit(1);
    }

    current_policy = *policy;
}

// Insert a free block according to the allocation policy.
static void insert_free_block(list_t *freelist,
                              block_t *blk, int policy) {

    blk->pid = 0;

    switch (policy) {
        case 1:
            list_add_to_back(freelist, blk);
            break;

        case 2:
            list_add_ascending_by_blocksize(freelist, blk);
            break;

        case 3:
            list_add_descending_by_blocksize(freelist, blk);
            break;

        default:
            list_add_to_back(freelist, blk);
            break;
    }
}

void allocate_memory(list_t *freelist,
                     list_t *alloclist,
                     int pid,
                     int blocksize,
                     int policy) {

    // Reject invalid allocation sizes.
    if (blocksize <= 0) {
        printf("Error: Memory Allocation %d blocks\n",
               blocksize);
        return;
    }

    // Find the first available block large enough.
    int index = list_get_index_of_by_Size(
        freelist, blocksize
    );

    if (index == -1) {
        printf("Error: Memory Allocation %d blocks\n",
               blocksize);
        return;
    }

    // Remove the selected block from the free list.
    block_t *blk = list_remove_at_index(freelist, index);

    if (blk == NULL) {
        return;
    }

    // Save the original ending address.
    int original_end = blk->end;

    // Allocate the requested amount of memory.
    blk->pid = pid;
    blk->end = blk->start + blocksize - 1;

    // Insert allocated memory in ascending address order.
    list_add_ascending_by_address(alloclist, blk);

    // Create a fragment only if unused memory remains.
    if (blk->end < original_end) {

        block_t *fragment = malloc(sizeof(block_t));

        if (fragment == NULL) {
            perror("malloc");
            exit(EXIT_FAILURE);
        }

        fragment->pid = 0;
        fragment->start = blk->end + 1;
        fragment->end = original_end;

        // Return the fragment according to the policy.
        insert_free_block(freelist, fragment, policy);
    }
}

void deallocate_memory(list_t *alloclist,
                       list_t *freelist,
                       int pid,
                       int policy) {

    // Find the block belonging to the requested process.
    int index = list_get_index_of_by_Pid(alloclist, pid);

    if (index == -1) {
        printf("Error: Can't locate Memory Used by PID: %d\n",
               pid);
        return;
    }

    // Remove the block from the allocated list.
    block_t *blk = list_remove_at_index(alloclist, index);

    if (blk == NULL) {
        return;
    }

    // Mark the block as free.
    blk->pid = 0;

    // Return it according to the allocation policy.
    insert_free_block(freelist, blk, policy);
}

list_t* coalese_memory(list_t *list) {

    list_t *temp_list = list_alloc();
    block_t *blk;

    // Sort all free blocks in ascending address order.
    while ((blk = list_remove_from_front(list)) != NULL) {
        list_add_ascending_by_address(temp_list, blk);
    }

    // Merge physically adjacent blocks.
    list_coalese_nodes(temp_list);

    // Restore the ordering required by the allocation policy.
    while ((blk = list_remove_from_front(temp_list)) != NULL) {
        insert_free_block(list, blk, current_policy);
    }

    // The temporary list is now empty.
    list_free(temp_list);

    return list;
}

void print_list(list_t *list, char *message) {

    node_t *current = list->head;
    block_t *blk;
    int i = 0;

    printf("%s:\n", message);

    while (current != NULL) {

        blk = current->blk;

        printf("Block %d:\t START: %d\t END: %d",
               i, blk->start, blk->end);

        if (blk->pid != 0)
            printf("\t PID: %d\n", blk->pid);
        else
            printf("\n");

        current = current->next;
        i += 1;
    }
}

/* DO NOT MODIFY */
int main(int argc, char *argv[]) 
{
   int PARTITION_SIZE, inputdata[200][2], N = 0, Memory_Mgt_Policy;
  
   list_t *FREE_LIST = list_alloc();   // list that holds all free blocks (PID is always zero)
   list_t *ALLOC_LIST = list_alloc();  // list that holds all allocated blocks
   int i;
  
   if(argc != 3) {
       printf("usage: ./mmu <input file> -{F | B | W }  \n(F=FIFO | B=BESTFIT | W-WORSTFIT)\n");
       exit(1);
   }
  
   get_input(argv, inputdata, &N, &PARTITION_SIZE, &Memory_Mgt_Policy);
  
   // Allocated the initial partition of size PARTITION_SIZE
   
   block_t * partition = malloc(sizeof(block_t));   // create the partition meta data
   partition->start = 0;
   partition->end = PARTITION_SIZE + partition->start - 1;
                                   
   list_add_to_front(FREE_LIST, partition);          // add partition to free list
                                   
   for(i = 0; i < N; i++) // loop through all the input data and simulate a memory management policy
   {
       printf("************************\n");
       if(inputdata[i][0] != -99999 && inputdata[i][0] > 0) {
             printf("ALLOCATE: %d FROM PID: %d\n", inputdata[i][1], inputdata[i][0]);
             allocate_memory(FREE_LIST, ALLOC_LIST, inputdata[i][0], inputdata[i][1], Memory_Mgt_Policy);
       }
       else if (inputdata[i][0] != -99999 && inputdata[i][0] < 0) {
             printf("DEALLOCATE MEM: PID %d\n", abs(inputdata[i][0]));
             deallocate_memory(ALLOC_LIST, FREE_LIST, abs(inputdata[i][0]), Memory_Mgt_Policy);
       }
       else {
             printf("COALESCE/COMPACT\n");
             FREE_LIST = coalese_memory(FREE_LIST);
       }   
     
       printf("************************\n");
       print_list(FREE_LIST, "Free Memory");
       print_list(ALLOC_LIST,"\nAllocated Memory");
       printf("\n\n");
   }
  
   list_free(FREE_LIST);
   list_free(ALLOC_LIST);
  
   return 0;
}
