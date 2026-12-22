#ifndef NCC_NATIVE_E2_GRAPH_MATCH_CUH
#define NCC_NATIVE_E2_GRAPH_MATCH_CUH

/* Generic matcher for typed scalar rewrite patterns over native E2 SSA rows.
 * Pattern node IDs are local to a rule. Returned map entries are native E2
 * row IDs, so callers can use the same bindings for legality checks and edits.
 */
typedef struct {
    int op;                 /* -1 means a typed value binding. */
    int type;               /* Frozen E2 type code. */
    int port;               /* Input binding key, arg port, or -1. */
    int a, b;               /* Local pattern-node indices. */
    int arity;
    long long value;        /* Constant payload when op == OP_const. */
} NccE2PatternNode;

typedef struct {
    const NccE2PatternNode *nodes;
    int node_count;
    int root;
    int exact_function_rows;
    /* Optional whole-function CFG/phi constraints.  Null keeps the original
       scalar matcher contract byte-for-byte. */
    int block_count;
    int entry_block;
    const int *node_blocks;
    const int *block_entries;
    int cfg_edge_count;
    const struct NccE2PatternCfgEdge *cfg_edges;
    int phi_input_count;
    const struct NccE2PatternPhiInput *phi_inputs;
} NccE2GraphPattern;

typedef struct NccE2PatternCfgEdge {
    int from_block, to_block;
    int branch_node, target_port;
} NccE2PatternCfgEdge;

typedef struct NccE2PatternPhiInput {
    int phi_node, predecessor_block, port, value_node;
} NccE2PatternPhiInput;

/* Lossless native-table view of normalized R13 function snapshots.  These
 * records are data only; the scalar executor does not consume them. */
typedef struct NccE2CfgRowRecord {
    int op, type, block, ordinal, result_value, use_start, use_count;
    long long literal;
} NccE2CfgRowRecord;
typedef struct NccE2CfgUseRecord {
    int row, port, kind, value_id, predecessor_block, type;
    long long literal;
} NccE2CfgUseRecord;
typedef struct NccE2CfgBlockRecord {
    int entry, row_start, row_count;
} NccE2CfgBlockRecord;
typedef struct NccE2CfgEdgeRecord {
    int from_block, to_block, branch_row, target_port;
} NccE2CfgEdgeRecord;
typedef struct NccE2CfgSnapshotRecord {
    int row_start, row_count, use_start, use_count;
    int block_start, block_count, edge_start, edge_count;
    int arg_type_start, arg_count, return_type;
} NccE2CfgSnapshotRecord;
typedef struct NccE2CfgRuleRecord {
    int transformation_id, before_snapshot, after_snapshot;
    int native_shape, multi_block, active;
} NccE2CfgRuleRecord;

/* Validate a complete candidate E2 graph, then publish it in one pass. The
 * caller constructs the candidate in separate scratch storage; this function
 * performs no destination writes until every capacity and reference check has
 * succeeded. It therefore supports row/block/edge/phi count changes without
 * exposing a partially edited graph. */
static __device__ int ncc_e2_cfg_commit_candidate(
    int C, int E, int K, int G, int P, const long long *candidate_counts,
    const long long *candidate_rows, const long long *candidate_args,
    const long long *candidate_targets, const long long *candidate_mem,
    const long long *candidate_call, const long long *candidate_order,
    const long long *candidate_edges, const long long *candidate_blocks,
    const long long *candidate_phi, const unsigned char *candidate_live,
    const unsigned char *candidate_active, const unsigned char *candidate_reach,
    const long long *candidate_rep, long long *counts, long long *rows,
    long long *args, long long *targets, long long *mem, long long *call,
    long long *order, long long *edges, long long *blocks, long long *phi,
    unsigned char *live, unsigned char *active, unsigned char *reach,
    long long *rep) {
    if (C < 1 || E < 0 || K < 1 || G < 0 || P < 0 || !candidate_counts ||
        !candidate_rows || !candidate_args || !candidate_targets || !candidate_mem ||
        !candidate_call || !candidate_order || !candidate_edges || !candidate_blocks ||
        !candidate_phi || !candidate_live || !candidate_active || !candidate_reach ||
        !candidate_rep || !counts || !rows || !args || !targets || !mem || !call ||
        !order || !edges || !blocks || !phi || !live || !active || !reach || !rep)
        return 0;
    const long long *n = candidate_counts;
    if (n[0] < 0 || n[0] > C || n[1] < 0 || n[1] > n[0] || n[2] < 0 || n[2] > K || n[2] > 256 ||
        n[3] < 0 || n[3] > E || n[4] < 0 || n[4] > P || n[5] < 0 || n[5] > G ||
        n[7] < 0 || n[7] > 256 || n[0] != n[1] + n[3]) return 0;

    int live_rows = 0, actual_edges = 0, actual_phi = 0;
    int entry_count[256], block_rows[256];
    for (int f = 0; f < 256; ++f) { entry_count[f] = 0; block_rows[f] = 0; }
    for (int b = 0; b < n[2]; ++b) {
        long long fn = candidate_blocks[b * 4], entry = candidate_blocks[b * 4 + 2];
        if (fn < 0 || fn >= n[7] || (entry != 0 && entry != 1) ||
            candidate_blocks[b * 4 + 3] < 0) return 0;
        if (entry) {
            if (fn >= 256) return 0;
            entry_count[fn]++;
        }
    }
    for (int b = n[2]; b < K; ++b)
        if (candidate_blocks[b * 4] >= 0) return 0;
    for (int f = 0; f < n[7] && f < 256; ++f)
        if (entry_count[f] > 1) return 0;

    for (int r = 0; r < n[0]; ++r) {
        if (!candidate_live[r]) continue;
        live_rows++;
        long long b = candidate_rows[r * 7 + 2], fn = candidate_rows[r * 7 + 3];
        if (candidate_rows[r * 7] < 0 || candidate_rows[r * 7 + 1] < 0 ||
            b < 0 || b >= n[2] || fn != candidate_blocks[b * 4] ||
            candidate_active[r] > 1 || (candidate_active[r] && !candidate_live[r]) ||
            candidate_rep[r] < 0 || candidate_rep[r] >= n[0] || b >= 256)
            return 0;
        block_rows[b]++;
        for (int j = 0; j < 32; ++j) {
            long long v = candidate_args[r * 32 + j];
            if (v >= 0 && (v >= n[0] || !candidate_live[v] ||
                candidate_rows[v * 7 + 1] <= 0 || candidate_rows[v * 7 + 3] != fn)) return 0;
        }
        long long m = candidate_mem[r], c = candidate_call[r];
        if ((m >= 0 && (m >= n[0] || !candidate_live[m])) ||
            (c >= 0 && (c >= n[0] || !candidate_live[c]))) return 0;
        for (int j = 0; j < 2; ++j) {
            long long to = candidate_targets[r * 2 + j];
            if (to >= 0 && (to >= n[2] || candidate_blocks[to * 4] != fn)) return 0;
            if (to >= 0) {
                int edge_hits = 0;
                for (int e = 0; e < n[5]; ++e)
                    edge_hits += candidate_edges[e * 2] == b && candidate_edges[e * 2 + 1] == to;
                if (edge_hits != 1 || (candidate_rows[r * 7] == 40 && j != 0) ||
                    (candidate_rows[r * 7] != 40 && candidate_rows[r * 7] != 41)) return 0;
            }
        }
    }
    if (live_rows != n[1]) return 0;
    for (int b = 0; b < n[2] && b < 256; ++b)
        if (candidate_blocks[b * 4 + 3] != block_rows[b]) return 0;
    for (int r = n[0]; r < C; ++r)
        if (candidate_live[r] || candidate_active[r]) return 0;

    for (int i = 0; i < n[3]; ++i) {
        long long r = candidate_order[i];
        if (r < 0 || r >= n[0] || !candidate_live[r]) return 0;
    }
    for (int i = 0; i < n[5]; ++i) {
        long long from = candidate_edges[i * 2], to = candidate_edges[i * 2 + 1];
        if (from < 0 || from >= n[2] || to < 0 || to >= n[2] ||
            candidate_blocks[from * 4] != candidate_blocks[to * 4]) return 0;
        int target_hits = 0;
        for (int r = 0; r < n[0]; ++r) if (candidate_live[r] &&
            candidate_rows[r * 7 + 2] == from &&
            (candidate_rows[r * 7] == 40 || candidate_rows[r * 7] == 41))
            for (int port = 0; port < 2; ++port)
                target_hits += candidate_targets[r * 2 + port] == to;
        if (target_hits != 1) return 0;
        actual_edges++;
    }
    for (int i = n[5]; i < G; ++i)
        if (candidate_edges[i * 2] >= 0 || candidate_edges[i * 2 + 1] >= 0) return 0;
    for (int i = 0; i < n[4]; ++i) {
        long long r = candidate_phi[i * 3], pred = candidate_phi[i * 3 + 1], v = candidate_phi[i * 3 + 2];
        if (r < 0 || r >= n[0] || v < 0 || v >= n[0] || pred < 0 || pred >= n[2] ||
            !candidate_live[r] || !candidate_live[v] || candidate_rows[r * 7] != 6 ||
            candidate_rows[r * 7 + 1] != candidate_rows[v * 7 + 1] ||
            candidate_blocks[pred * 4] != candidate_rows[r * 7 + 3]) return 0;
        int has_edge = 0;
        for (int e = 0; e < n[5]; ++e)
            has_edge |= candidate_edges[e * 2] == pred &&
                        candidate_edges[e * 2 + 1] == candidate_rows[r * 7 + 2];
        if (!has_edge) return 0;
        for (int j = 0; j < i; ++j)
            if (candidate_phi[j * 3] == r && candidate_phi[j * 3 + 1] == pred) return 0;
        actual_phi++;
    }
    for (int i = n[4]; i < P; ++i)
        if (candidate_phi[i * 3] >= 0) return 0;
    if (actual_edges != n[5] || actual_phi != n[4]) return 0;
    for (int b = 0; b < K; ++b)
        if (candidate_reach[b] > 1) return 0;
    unsigned char expected_reach[256];
    for (int b = 0; b < n[2]; ++b) expected_reach[b] = 0;
    for (int b = 0; b < n[2]; ++b)
        if (candidate_blocks[b * 4 + 2]) expected_reach[b] = 1;
    for (int pass = 0; pass < n[2]; ++pass)
        for (int e = 0; e < n[5]; ++e)
            if (expected_reach[candidate_edges[e * 2]]) expected_reach[candidate_edges[e * 2 + 1]] = 1;
    for (int b = 0; b < n[2]; ++b)
        if (candidate_reach[b] != expected_reach[b]) return 0;

    /* No validation below this point: publication cannot fail part-way. */
    for (int i = 0; i < 8; ++i) counts[i] = n[i];
    for (int i = 0; i < C * 7; ++i) rows[i] = candidate_rows[i];
    for (int i = 0; i < C * 32; ++i) args[i] = candidate_args[i];
    for (int i = 0; i < C * 2; ++i) targets[i] = candidate_targets[i];
    for (int i = 0; i < C; ++i) {
        mem[i] = candidate_mem[i]; call[i] = candidate_call[i];
        live[i] = candidate_live[i]; active[i] = candidate_active[i]; rep[i] = candidate_rep[i];
    }
    for (int i = 0; i < E; ++i) order[i] = candidate_order[i];
    for (int i = 0; i < G * 2; ++i) edges[i] = candidate_edges[i];
    for (int i = 0; i < K * 4; ++i) blocks[i] = candidate_blocks[i];
    for (int i = 0; i < P * 3; ++i) phi[i] = candidate_phi[i];
    for (int i = 0; i < K; ++i) reach[i] = candidate_reach[i];
    return 1;
}

/* Exact whole-function matcher for the table format above.  It binds source
 * arguments/definitions, checks every instruction in block order, then checks
 * branch targets, the complete CFG edge set, and every phi incoming tuple.
 * Unsupported literal encodings and capacity overflows fail closed. */
static __device__ int ncc_e2_cfg_snapshot_match(
    const NccE2CfgSnapshotRecord *p, int anchor, int C, int E, int K, int G, int P,
    const long long *rows, const long long *args, const long long *targets,
    const long long *order, const long long *edges, const long long *blocks,
    const long long *phi, const unsigned char *live,
    const NccE2CfgRowRecord *pat_rows, const NccE2CfgUseRecord *pat_uses,
    const NccE2CfgBlockRecord *pat_blocks, const NccE2CfgEdgeRecord *pat_edges,
    const int *pat_arg_types, int *row_map, int *block_map) {
    if (!p || !rows || !args || !targets || !order || !edges || !blocks || !phi ||
        !live || !pat_rows || !pat_uses || !pat_blocks || !pat_edges || !pat_arg_types ||
        !row_map || !block_map || anchor < 0 || anchor >= C || !live[anchor] ||
        p->row_count < 1 || p->row_count > 128 || p->block_count < 1 ||
        p->block_count > 32 || p->arg_count > 32 || p->use_count > 512 ||
        p->edge_count > 128) return 0;
    const long long function = rows[anchor * 7 + 3];
    for (int i = 0; i < p->row_count; ++i) row_map[i] = -1;
    for (int i = 0; i < 32; ++i) block_map[i] = -1;

    /* Keep the native function/block numbering as the canonical block order.
       Reordered block numbering safely becomes a miss. */
    int actual_block_count = 0, expected_rows = p->row_count + p->arg_count;
    int literal_count = 0, phi_count = 0;
    for (int i = 0; i < p->use_count; ++i) {
        const NccE2CfgUseRecord *u = pat_uses + p->use_start + i;
        if (u->kind == 1) literal_count++;
        else if (u->kind != 0) return 0;
        if (u->predecessor_block >= 0) phi_count++;
    }
    expected_rows += literal_count;
    for (int b = 0; b < K; ++b) if (blocks[b * 4] == function) {
        if (actual_block_count >= p->block_count) return 0;
        block_map[actual_block_count++] = b;
    }
    if (actual_block_count != p->block_count) return 0;
    int function_rows = 0;
    for (int r = 0; r < C; ++r) function_rows += live[r] && rows[r * 7 + 3] == function;
    if (function_rows != expected_rows) return 0;

    for (int b = 0; b < p->block_count; ++b) {
        int actual = block_map[b];
        const NccE2CfgBlockRecord *pb = pat_blocks + p->block_start + b;
        if (actual < 0 || blocks[actual * 4 + 2] != pb->entry) return 0;
    }
    if (p->arg_count && !pat_blocks[p->block_start + 0].entry) return 0;

    int value_map[256];
    for (int i = 0; i < 256; ++i) value_map[i] = -1;
    for (int a = 0; a < p->arg_count; ++a) {
        int found = -1;
        for (int r = 0; r < C; ++r) if (live[r] && rows[r * 7 + 3] == function &&
            rows[r * 7] == 2 && rows[r * 7 + 5] == a &&
            rows[r * 7 + 1] == pat_arg_types[p->arg_type_start + a]) {
            if (found >= 0) return 0;
            found = r;
        }
        if (found < 0 || p->arg_count > 256 ||
            rows[found * 7 + 2] != block_map[0] || pat_arg_types[p->arg_type_start + a] < 0) return 0;
        value_map[a] = found;
    }

    int actual_literals = 0;
    for (int b = 0; b < p->block_count; ++b) {
        int actual = block_map[b], cursor = -1, literal_in_block = 0;
        for (int i = 0; i < p->row_count; ++i) {
            const NccE2CfgRowRecord *pr = pat_rows + p->row_start + i;
            if (pr->block != b) continue;
            if (pr->type < 0) return 0;
            int got = -1;
            for (int e = cursor + 1; e < E; ++e) {
                long long candidate = order[e];
                if (candidate < 0 || candidate >= C || !live[candidate] ||
                    rows[candidate * 7 + 3] != function || rows[candidate * 7 + 2] != actual) continue;
                if (rows[candidate * 7] == 2) { cursor = e; continue; }
                got = (int)candidate; cursor = e; break;
            }
            if (got < 0 || rows[got * 7] != pr->op ||
                (pr->type >= 0 && rows[got * 7 + 1] != pr->type)) return 0;
            if (pr->op == 3 && rows[got * 7 + 5] != pr->literal) return 0;
            if (i == 0 && got != anchor) return 0;
            row_map[i] = got;
            if (pr->result_value >= 0) {
                if (pr->result_value >= 256 || value_map[pr->result_value] >= 0) return 0;
                value_map[pr->result_value] = got;
            }
            int arity = 0;
            for (int j = 0; j < 32; ++j) arity += args[got * 32 + j] >= 0;
            if (arity != pr->use_count) return 0;
        }
        /* Literal rows are synthesized after source instructions by E2 import. */
        for (int e = cursor + 1; e < E; ++e) {
            long long candidate = order[e];
            if (candidate < 0 || candidate >= C || !live[candidate] ||
                rows[candidate * 7 + 3] != function || rows[candidate * 7 + 2] != actual) continue;
            if (rows[candidate * 7] != 3) return 0;
            actual_literals++; literal_in_block++; cursor = e;
        }
        for (int i = 0; i < p->use_count; ++i) {
            const NccE2CfgUseRecord *u = pat_uses + p->use_start + i;
            if (u->kind == 1 && pat_rows[u->row].block == b) literal_in_block--;
        }
        if (literal_in_block != 0) return 0;
    }
    if (actual_literals != literal_count) return 0;

    for (int i = 0; i < p->use_count; ++i) {
        const NccE2CfgUseRecord *u = pat_uses + p->use_start + i;
        if (u->row < p->row_start || u->row >= p->row_start + p->row_count ||
            u->port < 0 || u->port >= 32 || u->type < 0) return 0;
        int actual_row = row_map[u->row - p->row_start];
        long long actual_value = args[actual_row * 32 + u->port];
        if (actual_value < 0 || actual_value >= C) return 0;
        if (u->kind == 0) {
            if (u->value_id < 0 || u->value_id >= 256 || value_map[u->value_id] != actual_value) return 0;
        } else {
            if (rows[actual_value * 7] != 3 || rows[actual_value * 7 + 1] != u->type ||
                rows[actual_value * 7 + 5] != u->literal) return 0;
        }
        if (u->predecessor_block >= 0) {
            int hits = 0;
            for (int q = 0; q < P; ++q) hits += phi[q * 3] == actual_row &&
                phi[q * 3 + 1] == block_map[u->predecessor_block] && phi[q * 3 + 2] == actual_value;
            if (hits != 1) return 0;
        }
    }
    int actual_edges = 0, actual_phi = 0;
    for (int e = 0; e < G; ++e) {
        long long from = edges[e * 2], to = edges[e * 2 + 1];
        if (from >= 0 && from < K && to >= 0 && to < K &&
            blocks[from * 4] == function && blocks[to * 4] == function) actual_edges++;
    }
    if (actual_edges != p->edge_count) return 0;
    for (int i = 0; i < p->edge_count; ++i) {
        const NccE2CfgEdgeRecord *pe = pat_edges + p->edge_start + i;
        int branch = row_map[pe->branch_row - p->row_start];
        if (branch < 0 || branch >= C || targets[branch * 2 + pe->target_port] != block_map[pe->to_block]) return 0;
    }
    for (int q = 0; q < P; ++q) {
        long long row = phi[q * 3];
        if (row >= 0 && row < C && rows[row * 7 + 3] == function) actual_phi++;
    }
    if (actual_phi != phi_count) return 0;
    return 1;
}

/* Check exact CFG and phi relations after instruction/value matching.  Block
 * IDs are local to the rule; actual IDs are inferred from mapped instruction
 * rows.  The function is conservative: it rejects partial block mappings,
 * extra CFG edges, extra phi inputs, duplicate edges, and ambiguous maps. */
static __device__ int ncc_e2_cfg_relations_match(
    const NccE2GraphPattern *pattern, int C, int K, int G, int P,
    const long long *rows, const long long *targets, const long long *edges,
    const long long *blocks, const long long *phi, const int *map) {
    if (!pattern || pattern->block_count < 1 || pattern->block_count > 32 ||
        !pattern->node_blocks || !pattern->block_entries || !rows || !targets ||
        !edges || !blocks || !phi || !map || pattern->entry_block < 0 ||
        pattern->entry_block >= pattern->block_count || pattern->cfg_edge_count < 0 ||
        pattern->phi_input_count < 0 ||
        (pattern->cfg_edge_count && !pattern->cfg_edges) ||
        (pattern->phi_input_count && !pattern->phi_inputs)) return 0;

    int block_map[32];
    for (int b = 0; b < 32; ++b) block_map[b] = -1;
    long long function = -1;
    for (int i = 0; i < pattern->node_count; ++i) {
        int pb = pattern->node_blocks[i], row = map[i];
        if (pb < 0 || pb >= pattern->block_count || row < 0 || row >= C) return 0;
        long long fn = rows[row * 7 + 3], ab = rows[row * 7 + 2];
        if (function < 0) function = fn;
        if (fn != function || ab < 0 || ab >= K) return 0;
        if (block_map[pb] >= 0 && block_map[pb] != ab) return 0;
        block_map[pb] = (int)ab;
    }
    for (int b = 0; b < pattern->block_count; ++b) {
        int actual = block_map[b];
        if (actual < 0 || blocks[actual * 4] != function ||
            (blocks[actual * 4 + 2] != 0) != (pattern->block_entries[b] != 0)) return 0;
        for (int z = b + 1; z < pattern->block_count; ++z)
            if (block_map[z] == actual) return 0;
    }
    if (block_map[pattern->entry_block] < 0 ||
        blocks[block_map[pattern->entry_block] * 4 + 2] != 1) return 0;

    int actual_blocks = 0, actual_edges = 0, actual_phi = 0;
    for (int b = 0; b < K; ++b) actual_blocks += blocks[b * 4] == function;
    if (actual_blocks != pattern->block_count) return 0;
    for (int e = 0; e < G; ++e) {
        long long from = edges[e * 2], to = edges[e * 2 + 1];
        if (from >= 0 && from < K && to >= 0 && to < K &&
            blocks[from * 4] == function && blocks[to * 4] == function) actual_edges++;
    }
    if (actual_edges != pattern->cfg_edge_count) return 0;
    for (int i = 0; i < pattern->cfg_edge_count; ++i) {
        const NccE2PatternCfgEdge *e = pattern->cfg_edges + i;
        if (e->from_block < 0 || e->from_block >= pattern->block_count ||
            e->to_block < 0 || e->to_block >= pattern->block_count ||
            e->branch_node < 0 || e->branch_node >= pattern->node_count ||
            e->target_port < 0 || e->target_port > 1) return 0;
        int br = map[e->branch_node];
        if (br < 0 || br >= C || rows[br * 7 + 2] != block_map[e->from_block] ||
            targets[br * 2 + e->target_port] != block_map[e->to_block]) return 0;
        for (int j = i + 1; j < pattern->cfg_edge_count; ++j)
            if (pattern->cfg_edges[j].from_block == e->from_block &&
                pattern->cfg_edges[j].target_port == e->target_port) return 0;
    }

    for (int p = 0; p < P; ++p) {
        long long row = phi[p * 3];
        if (row >= 0 && row < C && rows[row * 7 + 3] == function) actual_phi++;
    }
    if (actual_phi != pattern->phi_input_count) return 0;
    for (int i = 0; i < pattern->phi_input_count; ++i) {
        const NccE2PatternPhiInput *x = pattern->phi_inputs + i;
        if (x->phi_node < 0 || x->phi_node >= pattern->node_count ||
            x->value_node < 0 || x->value_node >= pattern->node_count ||
            x->predecessor_block < 0 || x->predecessor_block >= pattern->block_count || x->port < 0)
            return 0;
        int row = map[x->phi_node], value = map[x->value_node], hits = 0;
        for (int p = 0; p < P; ++p)
            hits += phi[p * 3] == row && phi[p * 3 + 1] == block_map[x->predecessor_block] &&
                    phi[p * 3 + 2] == value;
        if (hits != 1) return 0;
    }
    return 1;
}

/* Apply CFG/phi relation edits after a whole-function match.  Rows and block
 * identities stay fixed in this entry point; edge and phi counts may change.
 * Every slot is planned and every reference checked before the first store. */
static __device__ int ncc_e2_cfg_relations_apply_fixed(
    const NccE2GraphPattern *before, int C, int K, int G, int P,
    long long *rows, long long *targets, long long *edges, long long *blocks,
    long long *phi, const int *before_map, const int *after_map,
    const NccE2PatternCfgEdge *after_edges, int after_edge_count,
    const NccE2PatternPhiInput *after_phi, int after_phi_count,
    const int *after_node_blocks) {
    if (!before || !rows || !targets || !edges || !blocks || !phi || !before_map ||
        !after_map || !after_node_blocks || after_edge_count < 0 ||
        after_phi_count < 0 || after_edge_count > G || after_phi_count > P ||
        after_edge_count > 128 || after_phi_count > 512 || G > 128 || P > 512 ||
        before->block_count < 1 || before->block_count > 32 ||
        before->node_count < 1 || before->node_count > 32 ||
        (after_edge_count && !after_edges) || (after_phi_count && !after_phi)) return 0;
    int block_map[32];
    int edge_slots[128], phi_slots[512], old_phi_slots[512];
    int edge_slot_count = 0, phi_slot_count = 0, old_phi_count = 0;
    for (int b = 0; b < 32; ++b) block_map[b] = -1;
    for (int i = 0; i < before->node_count; ++i) {
        int pb = before->node_blocks[i], row = before_map[i], ab = after_node_blocks[i];
        if (pb < 0 || pb >= before->block_count || ab != pb || row < 0 || row >= C ||
            after_map[i] < 0 || after_map[i] >= C ||
            rows[row * 7 + 3] != rows[before_map[0] * 7 + 3]) return 0;
        long long block = rows[row * 7 + 2];
        if (block_map[pb] >= 0 && block_map[pb] != block) return 0;
        block_map[pb] = (int)block;
    }
    long long function = rows[before_map[0] * 7 + 3];
    for (int b = 0; b < before->block_count; ++b) {
        if (block_map[b] < 0 || block_map[b] >= K || blocks[block_map[b] * 4] != function ||
            (blocks[block_map[b] * 4 + 2] != 0) !=
                (before->block_entries && before->block_entries[b] != 0)) return 0;
        for (int z = b + 1; z < before->block_count; ++z)
            if (block_map[b] == block_map[z]) return 0;
    }
    for (int e = 0; e < G; ++e) {
        long long from = edges[e * 2], to = edges[e * 2 + 1];
        if (from >= 0 && from < K && to >= 0 && to < K &&
            blocks[from * 4] == function && blocks[to * 4] == function) {
            if (edge_slot_count >= 128) return 0;
            edge_slots[edge_slot_count++] = e;
        }
    }
    int old_edge_count = edge_slot_count;
    if (old_edge_count != before->cfg_edge_count) return 0;
    for (int e = 0; e < G && edge_slot_count < after_edge_count; ++e) {
        if (edges[e * 2] < 0 || edges[e * 2 + 1] < 0) {
            int used = 0;
            for (int j = 0; j < edge_slot_count; ++j) used |= edge_slots[j] == e;
            if (!used && edge_slot_count < 128) edge_slots[edge_slot_count++] = e;
        }
    }
    if (edge_slot_count < after_edge_count) return 0;
    /* Validate every destination and phi binding before changing any row. */
    for (int i = 0; i < after_edge_count; ++i) {
        const NccE2PatternCfgEdge *e = after_edges + i;
        if (e->from_block < 0 || e->from_block >= before->block_count ||
            e->to_block < 0 || e->to_block >= before->block_count ||
            e->branch_node < 0 || e->branch_node >= before->node_count ||
            e->target_port < 0 || e->target_port > 1 || after_map[e->branch_node] < 0 ||
            after_map[e->branch_node] >= C ||
            rows[after_map[e->branch_node] * 7 + 2] != block_map[e->from_block]) return 0;
        int op = rows[after_map[e->branch_node] * 7];
        if ((op == 40 && e->target_port != 0) || (op != 40 && op != 41)) return 0;
        for (int j = 0; j < i; ++j)
            if (after_edges[j].branch_node == e->branch_node &&
                after_edges[j].target_port == e->target_port) return 0;
    }
    for (int i = 0; i < after_phi_count; ++i) {
        const NccE2PatternPhiInput *x = after_phi + i;
        if (x->phi_node < 0 || x->phi_node >= before->node_count ||
            x->value_node < 0 || x->value_node >= before->node_count ||
            x->predecessor_block < 0 || x->predecessor_block >= before->block_count ||
            after_map[x->phi_node] < 0 || after_map[x->phi_node] >= C ||
            after_map[x->value_node] < 0 || after_map[x->value_node] >= C ||
            rows[after_map[x->phi_node] * 7] != 6 ||
            rows[after_map[x->phi_node] * 7 + 1] != rows[after_map[x->value_node] * 7 + 1] ||
            block_map[x->predecessor_block] < 0) return 0;
        for (int j = 0; j < i; ++j)
            if (after_phi[j].phi_node == x->phi_node &&
                after_phi[j].predecessor_block == x->predecessor_block) return 0;
    }
    /* Reuse old phi slots, then reserve currently empty slots. */
    for (int p = 0; p < P; ++p) {
        long long row = phi[p * 3];
        int owned = 0;
        for (int j = 0; j < before->node_count; ++j)
            if (row == before_map[j] && before->nodes[j].op == 6) { owned = 1; break; }
        if (owned) {
            if (old_phi_count >= 512) return 0;
            old_phi_slots[old_phi_count++] = p;
        }
    }
    if (old_phi_count != before->phi_input_count) return 0;
    for (int i = 0; i < old_phi_count; ++i) phi_slots[phi_slot_count++] = old_phi_slots[i];
    for (int p = 0; p < P && phi_slot_count < after_phi_count; ++p) {
        if (phi[p * 3] < 0) {
            int used = 0;
            for (int j = 0; j < phi_slot_count; ++j) used |= phi_slots[j] == p;
            if (!used) phi_slots[phi_slot_count++] = p;
        }
    }
    if (phi_slot_count < after_phi_count) return 0;

    /* Verify each phi predecessor is an outgoing edge into its owning block. */
    for (int i = 0; i < after_phi_count; ++i) {
        const NccE2PatternPhiInput *x = after_phi + i;
        int owner = (int)rows[after_map[x->phi_node] * 7 + 2], has_edge = 0;
        for (int e = 0; e < after_edge_count; ++e)
            has_edge |= block_map[after_edges[e].from_block] == block_map[x->predecessor_block] &&
                        block_map[after_edges[e].to_block] == owner;
        if (!has_edge) return 0;
    }
    /* The final relation counts must fit the supplied E2 capacities. */
    int function_edges = 0, function_phi = 0;
    for (int e = 0; e < G; ++e) {
        long long f = edges[e * 2], t = edges[e * 2 + 1];
        if (f >= 0 && f < K && t >= 0 && t < K &&
            blocks[f * 4] == function && blocks[t * 4] == function) function_edges++;
    }
    for (int p = 0; p < P; ++p) {
        long long r = phi[p * 3];
        if (r >= 0 && r < C && rows[r * 7 + 3] == function) function_phi++;
    }
    if (function_edges - old_edge_count + after_edge_count > G ||
        function_phi - old_phi_count + after_phi_count > P) return 0;

    for (int i = 0; i < before->cfg_edge_count; ++i) {
        const NccE2PatternCfgEdge *e = before->cfg_edges + i;
        int br = before_map[e->branch_node];
        targets[br * 2] = targets[br * 2 + 1] = -1;
    }
    for (int i = 0; i < after_edge_count; ++i) {
        const NccE2PatternCfgEdge *e = after_edges + i;
        int br = after_map[e->branch_node];
        targets[br * 2 + e->target_port] = block_map[e->to_block];
        edges[edge_slots[i] * 2] = block_map[e->from_block];
        edges[edge_slots[i] * 2 + 1] = block_map[e->to_block];
    }
    for (int i = after_edge_count; i < old_edge_count; ++i)
        edges[edge_slots[i] * 2] = edges[edge_slots[i] * 2 + 1] = -1;
    for (int i = 0; i < P; ++i) {
        long long row = phi[i * 3];
        int matched_phi = 0;
        for (int j = 0; j < before->node_count; ++j)
            matched_phi |= row == before_map[j] && before->nodes[j].op == 6;
        if (matched_phi) phi[i * 3] = phi[i * 3 + 1] = phi[i * 3 + 2] = -1;
    }
    for (int i = 0; i < after_phi_count; ++i) {
        const NccE2PatternPhiInput *x = after_phi + i;
        int row = after_map[x->phi_node], pred = block_map[x->predecessor_block];
        int slot = phi_slots[i];
        phi[slot * 3] = row; phi[slot * 3 + 1] = pred; phi[slot * 3 + 2] = after_map[x->value_node];
    }
    return 1;
}

static __device__ int ncc_e2_graph_match(const NccE2GraphPattern *pattern,
    int root_row, int C, int K, int G, int P, const long long *rows,
    const long long *args, const long long *targets, const long long *edges,
    const long long *blocks, const long long *phi, const unsigned char *live, int *map) {
    if (!pattern || !pattern->nodes || !rows || !args || !live || !map ||
        pattern->node_count < 1 || pattern->node_count > 32 ||
        pattern->root < 0 || pattern->root >= pattern->node_count ||
        root_row < 0 || root_row >= C || !live[root_row]) return 0;

    int stack_pattern[64], stack_row[64], top = 0;
    int binding[16];
    for (int i = 0; i < pattern->node_count; ++i) map[i] = -1;
    for (int i = 0; i < 16; ++i) binding[i] = -1;
    const long long function = rows[root_row * 7 + 3];
    const long long block = rows[root_row * 7 + 2];
    stack_pattern[top] = pattern->root;
    stack_row[top++] = root_row;

    while (top) {
        int p = stack_pattern[--top];
        int actual = stack_row[top];
        if (p < 0 || p >= pattern->node_count || actual < 0 || actual >= C ||
            !live[actual]) return 0;
        if (map[p] >= 0) {
            if (map[p] != actual) return 0;
            continue;
        }

        const NccE2PatternNode *n = pattern->nodes + p;
        const long long *r = rows + actual * 7;
        if (r[1] != n->type || r[3] != function ||
            (!pattern->block_count && r[2] != block)) return 0;
        if (n->op < 0) {
            if (n->port < 0 || n->port >= 16) return 0;
            if (binding[n->port] >= 0 && binding[n->port] != actual) return 0;
            binding[n->port] = actual;
            map[p] = actual;
            continue;
        }
        if (r[0] != n->op) return 0;
        if (n->op == 3 && r[5] != n->value) return 0;
        if (n->op == 2 && r[5] != n->port) return 0;
        if (n->arity < 0 || n->arity > 2) return 0;

        int arity = 0;
        for (int k = 0; k < 32; ++k) arity += args[actual * 32 + k] >= 0;
        if (arity != n->arity || top + n->arity > 64) return 0;
        map[p] = actual;
        if (n->arity > 0) {
            stack_pattern[top] = n->a;
            stack_row[top++] = (int)args[actual * 32];
        }
        if (n->arity > 1) {
            stack_pattern[top] = n->b;
            stack_row[top++] = (int)args[actual * 32 + 1];
        }
    }

    for (int i = 0; i < pattern->node_count; ++i) if (map[i] < 0) return 0;
    if (pattern->block_count && !ncc_e2_cfg_relations_match(pattern, C, K, G, P,
            rows, targets, edges, blocks, phi, map)) return 0;
    if (pattern->exact_function_rows) {
        int count = 0;
        for (int i = 0; i < C; ++i)
            count += live[i] && rows[i * 7 + 3] == function;
        if (count != pattern->node_count + 1) return 0;
    }
    return 1;
}

#endif
