/* Modular unit input/list_node: ListNode_PushFront. */

#include "game_api.h"
#include "input/controller_and_save.h"

void ListNode_PushFront(void *list_head, void *node) {
    InputListNode *head = list_head;
    InputListNode *elem = node;
    InputListNode *tail = head->prev;

    if (tail != NULL) {
        tail->next = elem;
    }
    elem->prev = tail;
    head->prev = elem;
}
