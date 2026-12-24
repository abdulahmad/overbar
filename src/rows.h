/* SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 * Copyright (c) 2026 abdulahmad
 *
 * Rows of a picture shared out over the look threads (src/look.c): fn is called with [from, to) bands that cover 0..rows, at the same time,
 * and ob_rows returns when all are done. Without SDL, one call. From one thread at a time only (the one that presents). */
#ifndef OB_ROWS_H
#define OB_ROWS_H
void ob_rows(void (*fn)(void *ctx, int from, int to), void *ctx, int rows);
#endif
