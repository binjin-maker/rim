#include "game.h"

static int gS[MAXT], par[MAXT];
static uint32_t openStamp[MAXT], closedStamp[MAXT], curStamp;
static int heapN[MAXT], heapF[MAXT], heapSize;
static uint16_t tmp[MAXT];

static void hpush(int n, int f) {
    int i = heapSize++;
    heapN[i] = n;
    heapF[i] = f;
    while (i > 0) {
        int p = (i - 1) >> 1;
        if (heapF[p] <= heapF[i]) break;
        int tn = heapN[p], tf = heapF[p];
        heapN[p] = heapN[i];
        heapF[p] = heapF[i];
        heapN[i] = tn;
        heapF[i] = tf;
        i = p;
    }
}
static int hpop(void) {
    int r = heapN[0];
    heapSize--;
    heapN[0] = heapN[heapSize];
    heapF[0] = heapF[heapSize];
    int i = 0;
    for (;;) {
        int l = i * 2 + 1, rr = l + 1, m = i;
        if (l < heapSize && heapF[l] < heapF[m]) m = l;
        if (rr < heapSize && heapF[rr] < heapF[m]) m = rr;
        if (m == i) break;
        int tn = heapN[m], tf = heapF[m];
        heapN[m] = heapN[i];
        heapF[m] = heapF[i];
        heapN[i] = tn;
        heapF[i] = tf;
        i = m;
    }
    return r;
}

static int door_cost(int t, int faction) {
    int b = G->bldAt[t] - 1;
    if (b < 0) return 0;
    Bld *B = &G->blds[b];
    if (B->state != BS_DONE || !(BLDS[B->def].flags & BF_DOOR)) return 0;
    if (faction == -2) return -1;
    if (faction == FAC_PLAYER || faction == FAC_COUNT) return 4;
    if (faction == FAC_WILD && B->faction == FAC_PLAYER) return -1;
    if (B->faction == FAC_PLAYER) return 90;
    return 4;
}

int pathMaxExpand = 70000;
long pathExpandTotal;

int path_find(int from, int to, int adjacentOk, int faction, uint16_t *out, int maxLen, int *len) {
    *len = 0;
    if (from < 0 || to < 0) return 0;
    if (from == to) return 1;
    int W = G->W;
    int tx = TX(to), ty = TY(to);
    if (!adjacentOk && PATHCOST[to] == 255) return 0;
    if (++curStamp == 0) { memset(openStamp, 0, sizeof openStamp); memset(closedStamp, 0, sizeof closedStamp); curStamp = 1; }
    heapSize = 0;
    gS[from] = 0;
    par[from] = -1;
    openStamp[from] = curStamp;
    hpush(from, 0);
    int goal = -1, expanded = 0;
    static const int DX[8] = {0, 1, 0, -1, 1, 1, -1, -1};
    static const int DY[8] = {-1, 0, 1, 0, -1, 1, 1, -1};
    while (heapSize > 0) {
        int c = hpop();
        if (closedStamp[c] == curStamp) continue;
        closedStamp[c] = curStamp;
        int cx = c % W, cy = c / W;
        if (c == to) { goal = c; break; }
        if (adjacentOk && abs(cx - tx) <= 1 && abs(cy - ty) <= 1 && c != to) {
            int ok = 1;
            if (abs(cx - tx) == 1 && abs(cy - ty) == 1 && adjacentOk == 2) ok = 0;
            if (ok) { goal = c; break; }
        }
        if (++expanded > pathMaxExpand) break;
        for (int k = 0; k < 8; k++) {
            int nx = cx + DX[k], ny = cy + DY[k];
            if (!INB(nx, ny)) continue;
            int n = ny * W + nx;
            if (closedStamp[n] == curStamp) continue;
            int pc = PATHCOST[n];
            if (pc == 255) continue;
            int dc = door_cost(n, faction);
            if (dc < 0) continue;
            if (k >= 4) {
                if (PATHCOST[cy * W + nx] == 255 || PATHCOST[ny * W + cx] == 255) continue;
                if (door_cost(cy * W + nx, faction) != 0 || door_cost(ny * W + cx, faction) != 0) continue;
            }
            int g = gS[c] + (k >= 4 ? 18 : 13) + pc + dc;
            if (openStamp[n] == curStamp && gS[n] <= g) continue;
            openStamp[n] = curStamp;
            gS[n] = g;
            par[n] = c;
            int hx = abs(nx - tx), hy = abs(ny - ty);
            int h = hx > hy ? hx * 13 + hy * 5 : hy * 13 + hx * 5;
            hpush(n, g + h);
        }
    }
    pathExpandTotal += expanded;
    if (goal < 0) return 0;
    int n = 0;
    for (int c = goal; c != from && c >= 0; c = par[c]) {
        if (n >= MAXT) return 0;
        tmp[n++] = (uint16_t)c;
    }
    if (n > maxLen) {
        int keep = maxLen;
        for (int i = 0; i < keep; i++) out[i] = tmp[n - 1 - i];
        *len = keep;
        return 2;
    }
    for (int i = 0; i < n; i++) out[i] = tmp[n - 1 - i];
    *len = n;
    return 1;
}
