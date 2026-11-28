/* collection - A high-performance C data structure library
 * Copyright (C) 2026-2027 Yixiang Qiu
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#include <errno.h>
#include <skiplist.h>
#include <stdlib.h>
#include <string.h>

static int random_level(void)
{
    int level = 1;
    while (level < SKIPLIST_MAX_LEVEL && (rand() & 1))
        level++;
    return level;
}

static struct skiplist_node *alloc_node(int level, void *key, void *val)
{
    struct skiplist_node *node;

    node = (struct skiplist_node *)calloc(
        1,
        sizeof(struct skiplist_node) + level * sizeof(struct skiplist_node *));
    if (!node)
        return NULL;

    node->level = level;
    skiplist_key(node) = key;
    skiplist_val(node) = val;
    return node;
}

static void free_node(struct skiplist *s, struct skiplist_node *node)
{
    if (skiplist_keyfree(s))
        skiplist_keyfree(s)(skiplist_key(node));
    if (skiplist_valfree(s))
        skiplist_valfree(s)(skiplist_val(node));
    free(node);
}

static struct skiplist_node *find_node(struct skiplist *s, const void *key)
{
    struct skiplist_node *cur = s->head;

    for (int i = s->level - 1; i >= 0; i--) {
        while (cur->next[i] &&
               skiplist_cmp(s)(skiplist_key(cur->next[i]), key) < 0)
            cur = cur->next[i];
    }

    cur = cur->next[0];
    if (cur && skiplist_cmp(s)(skiplist_key(cur), key) == 0)
        return cur;
    return NULL;
}

static struct skiplist_node *clone_node(struct skiplist *s,
                                        struct skiplist_node *src)
{
    struct skiplist_node *new;

    new = calloc(1, sizeof(struct skiplist_node) +
                        src->level * sizeof(struct skiplist_node *));
    if (!new)
        return NULL;
    new->level = src->level;

    if (skiplist_keydup(s)) {
        skiplist_key(new) = skiplist_keydup(s)(skiplist_key(src));
        if (!skiplist_key(new)) {
            free(new);
            return NULL;
        }
    } else
        skiplist_key(new) = skiplist_key(src);

    if (skiplist_valdup(s)) {
        skiplist_val(new) = skiplist_valdup(s)(skiplist_val(src));
        if (!skiplist_val(new)) {
            if (skiplist_keydup(s))
                skiplist_keyfree(s)(skiplist_key(new));
            free(new);
            return NULL;
        }
    } else
        skiplist_val(new) = skiplist_val(src);

    return new;
}

void skiplist_free(struct skiplist *s)
{
    if (!s)
        return;

    skiplist_clear(s);
    free(s->head);
    s->head = NULL;
}

void skiplist_clear(struct skiplist *s)
{
    struct skiplist_node *cur = s->head->next[0];
    struct skiplist_node *next;

    while (cur) {
        next = cur->next[0];
        free_node(s, cur);
        cur = next;
    }

    for (int i = 0; i < SKIPLIST_MAX_LEVEL; i++)
        s->head->next[i] = NULL;
    s->level = 1;
    s->len = 0;
}

int skiplist_init(struct skiplist *s, struct skiplist_fns *fns)
{
    memset(s, 0, sizeof(struct skiplist));

    s->head = alloc_node(SKIPLIST_MAX_LEVEL, NULL, NULL);
    if (!s->head)
        return -ENOMEM;

    s->len = 0;
    s->level = 1;

    if (fns) {
        if (fns->keydup)
            skiplist_setkeydup(s, fns->keydup);
        if (fns->valdup)
            skiplist_setvaldup(s, fns->valdup);
        if (fns->keyfree)
            skiplist_setkeyfree(s, fns->keyfree);
        if (fns->valfree)
            skiplist_setvalfree(s, fns->valfree);
        if (fns->cmp)
            skiplist_setcmp(s, fns->cmp);
    }
    return 0;
}

int skiplist_get(struct skiplist *s, const void *key, void **val)
{
    struct skiplist_node *node = find_node(s, key);
    if (!node)
        return -ENOENT;
    *val = skiplist_val(node);
    return 0;
}

int skiplist_getn(struct skiplist *s, const void *key,
                  struct skiplist_node **node)
{
    *node = find_node(s, key);
    return *node == NULL ? -ENOENT : 0;
}

int skiplist_deln(struct skiplist *s, struct skiplist_node *node,
                  struct skiplist_pair *pair)
{
    struct skiplist_node *update[SKIPLIST_MAX_LEVEL];
    struct skiplist_node *cur = s->head;
    const void *key = skiplist_key(node);

    for (int i = s->level - 1; i >= 0; i--) {
        while (cur->next[i] && cur->next[i] != node &&
               skiplist_cmp(s)(skiplist_key(cur->next[i]), key) < 0)
            cur = cur->next[i];
        update[i] = cur;
    }

    /* verify the node is actually in the list at level 0 */
    if (update[0]->next[0] != node)
        return -ENOENT;

    for (int i = 0; i < node->level; i++)
        update[i]->next[i] = node->next[i];

    s->len--;

    if (pair) {
        pair->key = skiplist_key(node);
        pair->val = skiplist_val(node);
        free(node);
    } else
        free_node(s, node);

    while (s->level > 1 && !s->head->next[s->level - 1])
        s->level--;

    return 0;
}

bool skiplist_has(struct skiplist *s, const void *key)
{
    return find_node(s, key) != NULL;
}

int skiplist_ins(struct skiplist *s, void *key, void *val)
{
    struct skiplist_node *update[SKIPLIST_MAX_LEVEL];
    struct skiplist_node *cur = s->head;
    struct skiplist_node *newnode;
    int lvl;

    /* find predecessors */
    for (int i = s->level - 1; i >= 0; i--) {
        while (cur->next[i] &&
               skiplist_cmp(s)(skiplist_key(cur->next[i]), key) < 0)
            cur = cur->next[i];
        update[i] = cur;
    }

    /* key already exists: update value */
    cur = cur->next[0];
    if (cur && skiplist_cmp(s)(skiplist_key(cur), key) == 0) {
        if (skiplist_valfree(s))
            skiplist_valfree(s)(skiplist_val(cur));
        skiplist_val(cur) = val;
        return 0;
    }

    /* splice new node */
    lvl = random_level();
    if (lvl > s->level) {
        for (int i = s->level; i < lvl; i++)
            update[i] = s->head;
        s->level = lvl;
    }

    newnode = alloc_node(lvl, key, val);
    if (!newnode)
        return -ENOMEM;

    for (int i = 0; i < lvl; i++) {
        newnode->next[i] = update[i]->next[i];
        update[i]->next[i] = newnode;
    }

    s->len++;
    return 0;
}

int skiplist_del(struct skiplist *s, const void *key)
{
    struct skiplist_node *update[SKIPLIST_MAX_LEVEL];
    struct skiplist_node *cur = s->head;
    struct skiplist_node *target;

    /* find predecessors */
    for (int i = s->level - 1; i >= 0; i--) {
        while (cur->next[i] &&
               skiplist_cmp(s)(skiplist_key(cur->next[i]), key) < 0)
            cur = cur->next[i];
        update[i] = cur;
    }

    target = cur->next[0];
    if (!target || skiplist_cmp(s)(skiplist_key(target), key) != 0)
        return -ENOENT;

    /* unlink at every level */
    for (int i = 0; i < target->level; i++)
        update[i]->next[i] = target->next[i];

    free_node(s, target);
    s->len--;

    /* shrink level */
    while (s->level > 1 && !s->head->next[s->level - 1])
        s->level--;

    return 0;
}

int skiplist_dup(struct skiplist *s, struct skiplist *dup)
{
    struct skiplist_node *tail[SKIPLIST_MAX_LEVEL];
    struct skiplist_node *cur;

    if (s == dup)
        return -EINVAL;

    memset(dup, 0, sizeof(struct skiplist));
    dup->fns = s->fns;
    dup->level = s->level;
    dup->len = s->len;

    /* allocate head directly — do not run keydup/valdup on NULL sentinel */
    dup->head = alloc_node(SKIPLIST_MAX_LEVEL, NULL, NULL);
    if (!dup->head)
        return -ENOMEM;

    for (int i = 0; i < SKIPLIST_MAX_LEVEL; i++)
        tail[i] = dup->head;

    /* walk source in sorted order and wire all levels */
    for (cur = s->head->next[0]; cur; cur = cur->next[0]) {
        struct skiplist_node *new = clone_node(s, cur);
        if (!new) {
            skiplist_free(dup);
            return -ENOMEM;
        }
        for (int i = 0; i < new->level; i++) {
            tail[i]->next[i] = new;
            tail[i] = new;
        }
    }

    return 0;
}

void skiplist_iter_init(struct skiplist_iter *iter, struct skiplist *s)
{
    iter->node = s->head->next[0];
}

void skiplist_iter_next(struct skiplist_iter *iter)
{
    if (iter->node)
        iter->node = iter->node->next[0];
}

bool skiplist_iter_done(struct skiplist_iter *iter)
{
    return iter->node == NULL;
}

struct skiplist_node *skiplist_iter_node(struct skiplist_iter *iter)
{
    return iter->node;
}

struct skiplist_pair *skiplist_iter_get(struct skiplist_iter *iter)
{
    return iter->node ? &iter->node->pair : NULL;
}