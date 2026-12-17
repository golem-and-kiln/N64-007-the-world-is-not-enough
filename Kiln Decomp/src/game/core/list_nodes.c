/* Modular unit core/list_nodes: TwineListNode_UnlinkAndNotify, ListNode_InsertBefore, ListNode_RemoveFromPair and helpers. */

#include "game_api.h"
#include "core/lists_and_pools.h"

void TwineListNode_UnlinkAndNotify(void *node) {
    if (node != NULL) {
        TwineOverlayNode *elem = node;
        TwineOverlayNode *next_node = elem->next;
        TwineOverlayNode *prev_node = elem->prev;

        elem->next = NULL;
        elem->prev = NULL;
        gOverlayPool_Init_Counter -= 1;
        if (next_node != NULL) {
            next_node->prev = prev_node;
        }
        if (prev_node != NULL) {
            prev_node->next = next_node;
        }
        ListNode_PushFront(&gOverlayPool_Init_Block, node);
    }
}

void ListNode_InsertBefore(void *head_node, void *new_node) {
    TwinePairListNode *node = head_node;
    TwinePairListNode *anchor = new_node;
    TwinePairListNode *prev_node = anchor->prev;

    anchor->prev = node;
    node->next = anchor;
    node->prev = prev_node;
    if (prev_node != NULL) {
        prev_node->next = node;
    }
}

void ListNode_RemoveFromPair(void *node) {
    TwinePairListNode *cur = node;
    TwinePairListNode *next_node = cur->next;
    TwinePairListNode *prev_node = cur->prev;

    if (next_node != NULL) {
        next_node->prev = prev_node;
    }
    if (prev_node != NULL) {
        prev_node->next = next_node;
    }
    cur->prev = NULL;
    cur->next = NULL;
}

void ListNode_InsertSortedByPtr(void *target_node, void *list_head, void *new_node) {
    TwinePairListNode *target = target_node;
    TwinePairListNode *head = list_head;
    TwinePairListNode *cur = head->prev;
    TwinePairListNode *prev = cur;

    while (cur != NULL) {
        if (cur == target) {
            TwinePairListNode *after = target->prev;

            if (prev != target) {
                prev->prev = after;
                if (after != NULL) {
                    after->next = prev;
                }
            } else {
                head->prev = after;
                if (after != NULL) {
                    after->next = head;
                }
            }
            break;
        }
        prev = cur;
        cur = cur->prev;
    }
    ListNode_InsertBefore(target_node, new_node);
}

void ListNode_Unlink(void *node) {
    TwineActor *actor = node;
    TwineActor *prev_node = actor->room_prev;
    TwineActor *next_node = actor->room_next;

    if (prev_node != NULL) {
        prev_node->room_next = next_node;
    }
    if (next_node != NULL) {
        next_node->room_prev = prev_node;
    }
    actor->room_prev = NULL;
    actor->room_next = NULL;
    actor->room_head = NULL;
}

void ListNode_PopNextOffset10(void *list_head) {
    TwineActor *head = list_head;
    TwineActor *node = head->global_next;

    if (node != NULL) {
        TwineActor *next_node = node->global_next;

        head->global_next = next_node;
        if (next_node != NULL) {
            next_node->global_prev = head;
        }
        node->global_next = NULL;
        node->global_prev = NULL;
        node->owner = NULL;
    }
}

void *ListNode_PopFrontOffset4(void *list_head) {
    TwineOverlayNode *head = list_head;
    TwineOverlayNode *node = head->prev;

    if (node != NULL) {
        TwineOverlayNode *next_prev = node->prev;

        head->prev = next_prev;
        if (next_prev != NULL) {
            next_prev->next = head;
        }
        node->color_or_state = -1;
        node->text_ptr = 0;
        node->next = NULL;
        node->prev = NULL;
        node->text_flags = 0U;
        node->pos_y_or_flags = 0;
        node->text_len = 0;
        node->style_flags &= ~0xFCU;
    }
    return node;
}

void ListNode_PushNextOffset10(void *list_head, void *node) {
    TwineActor *head = list_head;
    TwineActor *item = node;
    TwineActor *old_next = head->global_next;

    item->global_prev = head;
    item->global_next = old_next;
    head->global_next = item;
    if (old_next != NULL) {
        old_next->global_prev = item;
    }
}

void *ListNode_AppendOffset10(void *list_head, void *node) {
    TwineActor *cur = list_head;
    TwineActor *tail = cur;
    TwineActor *item = node;

    if (cur != NULL) {
        do {
            tail = cur;
            cur = tail->global_next;
        } while (cur != NULL);
        tail->global_next = item;
        item->global_prev = tail;
        item->global_next = NULL;
    }
    return tail;
}

void ListNode_LinkNextOffset10(void *list_head, void *node) {
    TwineActor *head = list_head;
    TwineActor *item = node;
    TwineActor *old_next = head->global_next;

    item->global_prev = head;
    item->global_next = old_next;
    head->global_next = item;
    if (old_next != NULL) {
        old_next->global_prev = item;
    }
}

void ListNode_InsertIntoRoomList(void *node, void **room_head) {
    TwineActor *actor = node;
    TwineRoomActorList *room = (TwineRoomActorList *)room_head;

    if (room != NULL) {
        TwineActor *old_first = room->head;

        if (old_first != NULL) {
            old_first->room_prev = actor;
        }
        actor->room_prev = (TwineActor *)room;
        actor->room_next = old_first;
        room->head = actor;
        actor->room_head = room;
        return;
    }
    WorldRoom_AssignActorToRoom(Core_GetDefaultRoomList(), actor, 1U);
}

void ListNode_LinkOffset8(void *node, void *target) {
    TwineActor *item = node;
    TwineActor *anchor = target;
    TwineActor *old_child = anchor->child_next;

    if (old_child != NULL) {
        old_child->child_prev = item;
    }
    item->child_prev = anchor;
    item->child_next = old_child;
    anchor->child_next = item;
    anchor->child_prev = NULL;
}

void ListNode_InsertBeforeOffset8(void *node, void *target) {
    TwineActor *item = node;
    TwineActor *anchor = target;
    TwineActor *old_child = anchor->child_next;

    if (old_child != NULL) {
        old_child->child_prev = item;
    }
    item->child_prev = anchor;
    item->child_next = old_child;
    anchor->child_next = item;
    anchor->child_prev = NULL;
}
