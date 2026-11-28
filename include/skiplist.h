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

#ifndef _SKIPLIST_H
#define _SKIPLIST_H

/* Skip list. */

#include <stdbool.h>
#include <stddef.h>

#define SKIPLIST_MAX_LEVEL 32

struct skiplist_pair {
    void *key;
    void *val;
};

struct skiplist_fns {
    int (*cmp)(const void *, const void *);
    void (*keyfree)(void *key);
    void (*valfree)(void *val);
    void *(*keydup)(const void *key);
    void *(*valdup)(const void *val);
};

struct skiplist_node {
    struct skiplist_pair pair;
    int level;
    struct skiplist_node *next[];
};

struct skiplist {
    struct skiplist_node *head;
    int level;
    size_t len;
    struct skiplist_fns fns;
};

struct skiplist_iter {
    struct skiplist_node *node;
};

#define skiplist_len(s) ((s)->len)
#define skiplist_empty(s) ((s)->len == 0)

#define skiplist_pair(n) ((n)->pair)
#define skiplist_key(n) ((n)->pair.key)
#define skiplist_val(n) ((n)->pair.val)

#define skiplist_fns(s) ((s)->fns)
#define skiplist_cmp(s) ((s)->fns.cmp)
#define skiplist_keyfree(s) ((s)->fns.keyfree)
#define skiplist_valfree(s) ((s)->fns.valfree)
#define skiplist_keydup(s) ((s)->fns.keydup)
#define skiplist_valdup(s) ((s)->fns.valdup)
#define skiplist_setcmp(s, fn) ((s)->fns.cmp = (fn))
#define skiplist_setkeyfree(s, fn) ((s)->fns.keyfree = (fn))
#define skiplist_setvalfree(s, fn) ((s)->fns.valfree = (fn))
#define skiplist_setkeydup(s, fn) ((s)->fns.keydup = (fn))
#define skiplist_setvaldup(s, fn) ((s)->fns.valdup = (fn))

extern int skiplist_init(struct skiplist *s, struct skiplist_fns *fns);
extern void skiplist_free(struct skiplist *s);
extern void skiplist_clear(struct skiplist *s);

extern bool skiplist_has(struct skiplist *s, const void *key);
extern int skiplist_get(struct skiplist *s, const void *key, void **val);
extern int skiplist_getn(struct skiplist *s, const void *key,
                         struct skiplist_node **node);
extern int skiplist_ins(struct skiplist *s, void *key, void *val);
extern int skiplist_del(struct skiplist *s, const void *key);
extern int skiplist_deln(struct skiplist *s, struct skiplist_node *node,
                         struct skiplist_pair *pair);
extern int skiplist_dup(struct skiplist *s, struct skiplist *dup);

extern void skiplist_iter_init(struct skiplist_iter *iter, struct skiplist *s);
extern void skiplist_iter_next(struct skiplist_iter *iter);
extern bool skiplist_iter_done(struct skiplist_iter *iter);
extern struct skiplist_node *skiplist_iter_node(struct skiplist_iter *iter);
extern struct skiplist_pair *skiplist_iter_get(struct skiplist_iter *iter);

#endif /* _SKIPLIST_H */