#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <random>
#include <chrono>
#include <iomanip>
#include <cmath>

using namespace std;
using namespace std::chrono;

const int FIXED_SEED = 42;
const int NUM_RUNS = 5;
const int INF = 1000000000;

struct Edge
{
    int to;
    int w;
};

struct RandomGraph
{
    int V;
    long long E;
    vector<vector<int>> mat;
    vector<vector<Edge>> adj;
};

// Generates a guaranteed-connected undirected weighted graph with given V and density d
RandomGraph generateConnectedGraph(int V, double d, mt19937& rng)
{
    long long maxEdges = 1LL * V * (V - 1) / 2;
    long long targetE = (long long)round(d * maxEdges);
    if (targetE < V - 1)
    {
        targetE = V - 1;
    }
    if (targetE > maxEdges)
    {
        targetE = maxEdges;
    }

    RandomGraph g;
    g.V = V;
    g.E = targetE;
    g.mat.assign(V, vector<int>(V, 0));
    g.adj.assign(V, vector<Edge>());

    uniform_int_distribution<int> weightDist(1, 100);

    // 1. Build a random spanning tree first to guarantee connectivity
    vector<int> perm(V);
    for (int i = 0; i < V; ++i)
    {
        perm[i] = i;
    }
    for (int i = V - 1; i > 0; --i)
    {
        uniform_int_distribution<int> idxDist(0, i);
        int j = idxDist(rng);
        int tmp = perm[i];
        perm[i] = perm[j];
        perm[j] = tmp;
    }

    long long added = 0;
    for (int i = 1; i < V; ++i)
    {
        uniform_int_distribution<int> parentDist(0, i - 1);
        int u = perm[i];
        int v = perm[parentDist(rng)];
        int w = weightDist(rng);

        g.mat[u][v] = w;
        g.mat[v][u] = w;
        g.adj[u].push_back({ v, w });
        g.adj[v].push_back({ u, w });
        added++;
    }

    // 2. Add remaining random edges up to targetE
    if (targetE > maxEdges / 2)
    {
        // For dense graphs, collect all non-edges and shuffle
        vector<pair<int, int>> candidates;
        candidates.reserve(maxEdges - added);
        for (int u = 0; u < V; ++u)
        {
            for (int v = u + 1; v < V; ++v)
            {
                if (g.mat[u][v] == 0)
                {
                    candidates.push_back({ u, v });
                }
            }
        }
        for (int i = (int)candidates.size() - 1; i > 0; --i)
        {
            uniform_int_distribution<int> idxDist(0, i);
            int j = idxDist(rng);
            auto tmp = candidates[i];
            candidates[i] = candidates[j];
            candidates[j] = tmp;
        }
        long long needed = targetE - added;
        for (long long k = 0; k < needed && k < (long long)candidates.size(); ++k)
        {
            int u = candidates[k].first;
            int v = candidates[k].second;
            int w = weightDist(rng);
            g.mat[u][v] = w;
            g.mat[v][u] = w;
            g.adj[u].push_back({ v, w });
            g.adj[v].push_back({ u, w });
        }
    }
    else
    {
        // For sparse/medium graphs, sample random pairs directly
        uniform_int_distribution<int> nodeDist(0, V - 1);
        while (added < targetE)
        {
            int u = nodeDist(rng);
            int v = nodeDist(rng);
            if (u != v && g.mat[u][v] == 0)
            {
                int w = weightDist(rng);
                g.mat[u][v] = w;
                g.mat[v][u] = w;
                g.adj[u].push_back({ v, w });
                g.adj[v].push_back({ u, w });
                added++;
            }
        }
    }

    return g;
}

// ============================================================================
// E1: BFS and DFS on Adjacency Matrix vs Adjacency List
// ============================================================================
long long bfsMatrix(const RandomGraph& g)
{
    long long ops = 0;
    vector<int> vis(g.V, 0);
    vector<int> q;
    q.reserve(g.V);
    int head = 0;

    vis[0] = 1;
    q.push_back(0);

    while (head < (int)q.size())
    {
        int u = q[head++];
        for (int v = 0; v < g.V; ++v)
        {
            ops++; // Matrix cell inspection
            if (g.mat[u][v] != 0 && !vis[v])
            {
                vis[v] = 1;
                q.push_back(v);
            }
        }
    }
    return ops;
}

long long bfsList(const RandomGraph& g)
{
    long long ops = 0;
    vector<int> vis(g.V, 0);
    vector<int> q;
    q.reserve(g.V);
    int head = 0;

    vis[0] = 1;
    q.push_back(0);

    while (head < (int)q.size())
    {
        int u = q[head++];
        ops++;
        for (const Edge& e : g.adj[u])
        {
            ops++; // Edge inspection
            if (!vis[e.to])
            {
                vis[e.to] = 1;
                q.push_back(e.to);
            }
        }
    }
    return ops;
}

void dfsMatHelper(int u, const RandomGraph& g, vector<int>& vis, long long& ops)
{
    vis[u] = 1;
    for (int v = 0; v < g.V; ++v)
    {
        ops++;
        if (g.mat[u][v] != 0 && !vis[v])
        {
            dfsMatHelper(v, g, vis, ops);
        }
    }
}

long long dfsMatrix(const RandomGraph& g)
{
    long long ops = 0;
    vector<int> vis(g.V, 0);
    dfsMatHelper(0, g, vis, ops);
    return ops;
}

void dfsListHelper(int u, const RandomGraph& g, vector<int>& vis, long long& ops)
{
    vis[u] = 1;
    ops++;
    for (const Edge& e : g.adj[u])
    {
        ops++;
        if (!vis[e.to])
        {
            dfsListHelper(e.to, g, vis, ops);
        }
    }
}

long long dfsList(const RandomGraph& g)
{
    long long ops = 0;
    vector<int> vis(g.V, 0);
    dfsListHelper(0, g, vis, ops);
    return ops;
}

// ============================================================================
// Indexed Binary Min-Heap (supports true O(log V) decrease-key & counts swaps)
// ============================================================================
struct IndexedMinHeap
{
    vector<int> heap;  // heap[pos] = vertex
    vector<int> pos;   // pos[vertex] = index in heap (-1 if not present)
    vector<int> key;   // key[vertex] = current priority
    long long swaps = 0;
    long long decreaseKeys = 0;

    IndexedMinHeap(int n) : pos(n, -1), key(n, INF)
    {
        heap.reserve(n);
    }

    bool empty() const
    {
        return heap.empty();
    }

    void swapNodes(int i, int j)
    {
        swaps++;
        int u = heap[i];
        int v = heap[j];
        heap[i] = v;
        heap[j] = u;
        pos[v] = i;
        pos[u] = j;
    }

    void siftUp(int idx)
    {
        while (idx > 0)
        {
            int p = (idx - 1) / 2;
            if (key[heap[idx]] < key[heap[p]])
            {
                swapNodes(idx, p);
                idx = p;
            }
            else
            {
                break;
            }
        }
    }

    void siftDown(int idx)
    {
        int n = (int)heap.size();
        while (true)
        {
            int l = 2 * idx + 1;
            int r = 2 * idx + 2;
            int smallest = idx;

            if (l < n && key[heap[l]] < key[heap[smallest]])
            {
                smallest = l;
            }
            if (r < n && key[heap[r]] < key[heap[smallest]])
            {
                smallest = r;
            }
            if (smallest != idx)
            {
                swapNodes(idx, smallest);
                idx = smallest;
            }
            else
            {
                break;
            }
        }
    }

    void pushOrDecreaseKey(int v, int newKey)
    {
        key[v] = newKey;
        if (pos[v] == -1)
        {
            int idx = (int)heap.size();
            heap.push_back(v);
            pos[v] = idx;
            siftUp(idx);
        }
        else
        {
            decreaseKeys++;
            siftUp(pos[v]);
        }
    }

    int popMin()
    {
        int topV = heap[0];
        int lastV = heap.back();
        heap[0] = lastV;
        pos[lastV] = 0;
        pos[topV] = -1;
        heap.pop_back();
        if (!heap.empty())
        {
            siftDown(0);
        }
        return topV;
    }
};

// ============================================================================
// E2 & E3: Prim's and Dijkstra's (Array vs Heap)
// ============================================================================
struct Metrics
{
    double timeMs = 0.0;
    long long ops = 0;
    long long decreaseKeys = 0;
};

Metrics primArray(const RandomGraph& g)
{
    auto t0 = high_resolution_clock::now();
    int V = g.V;
    vector<int> minDist(V, INF);
    vector<int> inMST(V, 0);
    minDist[0] = 0;

    long long ops = 0;
    for (int step = 0; step < V; ++step)
    {
        int u = -1;
        for (int i = 0; i < V; ++i)
        {
            ops++; // Selection comparison
            if (!inMST[i] && (u == -1 || minDist[i] < minDist[u]))
            {
                u = i;
            }
        }
        inMST[u] = 1;
        for (int v = 0; v < V; ++v)
        {
            ops++; // Relaxation check
            int w = g.mat[u][v];
            if (w != 0 && !inMST[v] && w < minDist[v])
            {
                minDist[v] = w;
            }
        }
    }
    auto t1 = high_resolution_clock::now();
    double ms = duration<double, milli>(t1 - t0).count();
    return { ms, ops, 0 };
}

Metrics primHeap(const RandomGraph& g)
{
    auto t0 = high_resolution_clock::now();
    int V = g.V;
    vector<int> inMST(V, 0);
    IndexedMinHeap pq(V);
    pq.pushOrDecreaseKey(0, 0);

    long long relaxChecks = 0;
    while (!pq.empty())
    {
        int u = pq.popMin();
        inMST[u] = 1;

        for (const Edge& e : g.adj[u])
        {
            relaxChecks++;
            int v = e.to;
            if (!inMST[v] && e.w < pq.key[v])
            {
                pq.pushOrDecreaseKey(v, e.w);
            }
        }
    }
    auto t1 = high_resolution_clock::now();
    double ms = duration<double, milli>(t1 - t0).count();
    return { ms, relaxChecks + pq.swaps, pq.decreaseKeys };
}

Metrics dijkstraArray(const RandomGraph& g)
{
    auto t0 = high_resolution_clock::now();
    int V = g.V;
    vector<int> dist(V, INF);
    vector<int> vis(V, 0);
    dist[0] = 0;

    long long ops = 0;
    for (int step = 0; step < V; ++step)
    {
        int u = -1;
        for (int i = 0; i < V; ++i)
        {
            ops++;
            if (!vis[i] && (u == -1 || dist[i] < dist[u]))
            {
                u = i;
            }
        }
        if (u == -1 || dist[u] == INF)
        {
            break;
        }
        vis[u] = 1;

        for (int v = 0; v < V; ++v)
        {
            ops++;
            int w = g.mat[u][v];
            if (w != 0 && !vis[v] && dist[u] + w < dist[v])
            {
                dist[v] = dist[u] + w;
            }
        }
    }
    auto t1 = high_resolution_clock::now();
    double ms = duration<double, milli>(t1 - t0).count();
    return { ms, ops, 0 };
}

Metrics dijkstraHeap(const RandomGraph& g)
{
    auto t0 = high_resolution_clock::now();
    int V = g.V;
    vector<int> vis(V, 0);
    IndexedMinHeap pq(V);
    pq.pushOrDecreaseKey(0, 0);

    long long relaxChecks = 0;
    while (!pq.empty())
    {
        int u = pq.popMin();
        vis[u] = 1;
        int du = pq.key[u];

        for (const Edge& e : g.adj[u])
        {
            relaxChecks++;
            int v = e.to;
            if (!vis[v] && du + e.w < pq.key[v])
            {
                pq.pushOrDecreaseKey(v, du + e.w);
            }
        }
    }
    auto t1 = high_resolution_clock::now();
    double ms = duration<double, milli>(t1 - t0).count();
    return { ms, relaxChecks + pq.swaps, pq.decreaseKeys };
}

// ============================================================================
// E6: Word Ladder (Plain BFS vs Bidirectional BFS)
// ============================================================================
struct StringSet
{
    vector<vector<string>> buckets;
    int count = 0;

    StringSet(int b = 65537) : buckets(b)
    {
    }

    size_t hashStr(const string& s) const
    {
        size_t h = 5381;
        for (char c : s)
        {
            h = ((h << 5) + h) + (unsigned char)c;
        }
        return h % buckets.size();
    }

    bool contains(const string& s) const
    {
        size_t idx = hashStr(s);
        for (const string& item : buckets[idx])
        {
            if (item == s)
            {
                return true;
            }
        }
        return false;
    }

    bool insert(const string& s)
    {
        size_t idx = hashStr(s);
        for (const string& item : buckets[idx])
        {
            if (item == s)
            {
                return false;
            }
        }
        buckets[idx].push_back(s);
        count++;
        return true;
    }

    bool erase(const string& s)
    {
        size_t idx = hashStr(s);
        for (size_t i = 0; i < buckets[idx].size(); ++i)
        {
            if (buckets[idx][i] == s)
            {
                buckets[idx][i] = buckets[idx].back();
                buckets[idx].pop_back();
                count--;
                return true;
            }
        }
        return false;
    }

    vector<string> toVector() const
    {
        vector<string> res;
        res.reserve(count);
        for (const auto& b : buckets)
        {
            for (const string& s : b)
            {
                res.push_back(s);
            }
        }
        return res;
    }
};

int wordLadderPlain(const string& beginW, const string& endW,
    const vector<string>& wordList, long long& popped)
{
    popped = 0;
    StringSet dict(65537);
    for (const string& w : wordList)
    {
        dict.insert(w);
    }
    if (!dict.contains(endW))
    {
        return 0;
    }

    vector<string> qWords;
    vector<int> qSteps;
    qWords.push_back(beginW);
    qSteps.push_back(1);
    dict.erase(beginW);
    int head = 0;

    while (head < (int)qWords.size())
    {
        string w = qWords[head];
        int step = qSteps[head];
        head++;
        popped++;

        if (w == endW)
        {
            return step;
        }

        for (int i = 0; i < (int)w.size(); ++i)
        {
            char orig = w[i];
            for (char c = 'a'; c <= 'z'; ++c)
            {
                if (c == orig)
                {
                    continue;
                }
                w[i] = c;
                if (dict.contains(w))
                {
                    dict.erase(w);
                    qWords.push_back(w);
                    qSteps.push_back(step + 1);
                }
            }
            w[i] = orig;
        }
    }
    return 0;
}

int wordLadderBi(const string& beginW, const string& endW,
    const vector<string>& wordList, long long& popped)
{
    popped = 0;
    StringSet dict(65537);
    for (const string& w : wordList)
    {
        dict.insert(w);
    }
    if (!dict.contains(endW))
    {
        return 0;
    }

    StringSet frontSet(8191), backSet(8191);
    frontSet.insert(beginW);
    backSet.insert(endW);
    dict.erase(beginW);
    dict.erase(endW);

    int steps = 1;
    while (frontSet.count > 0 && backSet.count > 0)
    {
        if (frontSet.count > backSet.count)
        {
            swap(frontSet, backSet);
        }

        StringSet nextSet(8191);
        vector<string> currList = frontSet.toVector();
        for (string w : currList)
        {
            popped++;
            for (int i = 0; i < (int)w.size(); ++i)
            {
                char orig = w[i];
                for (char c = 'a'; c <= 'z'; ++c)
                {
                    if (c == orig)
                    {
                        continue;
                    }
                    w[i] = c;
                    if (backSet.contains(w))
                    {
                        return steps + 1;
                    }
                    if (dict.contains(w))
                    {
                        dict.erase(w);
                        nextSet.insert(w);
                    }
                }
                w[i] = orig;
            }
        }
        frontSet = move(nextSet);
        steps++;
    }
    return 0;
}

vector<string> buildWordDict(int N, int len, int chainLen,
    string& beginW, string& endW, mt19937& rng)
{
    StringSet set(100003);
    beginW = string(len, 'a');
    string cur = beginW;
    for (int s = 1; s < chainLen; ++s)
    {
        int pos = s % len;
        cur[pos] = (char)('a' + ((cur[pos] - 'a' + 1) % 26));
        set.insert(cur);
    }
    endW = cur;

    while (set.count < N)
    {
        string w(len, 'a');
        for (int i = 0; i < len; ++i)
        {
            w[i] = (char)('a' + (rng() % 26));
        }
        if (w != beginW)
        {
            set.insert(w);
        }
    }
    return set.toVector();
}

// ============================================================================
// Main Benchmark Runner
// ============================================================================
int main()
{
    mt19937 rng(FIXED_SEED);
    cout << fixed << setprecision(4);

    vector<int> vList = { 500, 1000, 2000, 4000 };
    vector<double> dList = { 0.01, 0.1, 0.5 };

    // --- E1, E2, E3 ---
    ofstream f1("e1.csv"), f2("e2.csv"), f3("e3.csv");
    f1 << "V,d,bfs_mat_ms,bfs_mat_ops,bfs_list_ms,bfs_list_ops,dfs_mat_ms,dfs_mat_ops,dfs_list_ms,dfs_list_ops\n";
    f2 << "V,d,prim_arr_ms,prim_arr_ops,prim_heap_ms,prim_heap_ops\n";
    f3 << "V,d,dijk_arr_ms,dijk_arr_ops,dijk_heap_ms,dijk_heap_ops\n";

    cout << "=== RUNNING E1, E2, E3 (Averaged over " << NUM_RUNS << " runs) ===\n";
    for (int V : vList)
    {
        for (double d : dList)
        {
            double bMatMs = 0, bListMs = 0, dMatMs = 0, dListMs = 0;
            long long bMatOps = 0, bListOps = 0, dMatOps = 0, dListOps = 0;

            Metrics pArrSum, pHeapSum, dArrSum, dHeapSum;

            for (int r = 0; r < NUM_RUNS; ++r)
            {
                RandomGraph g = generateConnectedGraph(V, d, rng);

                // E1
                auto t0 = high_resolution_clock::now();
                bMatOps += bfsMatrix(g);
                auto t1 = high_resolution_clock::now();
                bMatMs += duration<double, milli>(t1 - t0).count();

                t0 = high_resolution_clock::now();
                bListOps += bfsList(g);
                t1 = high_resolution_clock::now();
                bListMs += duration<double, milli>(t1 - t0).count();

                t0 = high_resolution_clock::now();
                dMatOps += dfsMatrix(g);
                t1 = high_resolution_clock::now();
                dMatMs += duration<double, milli>(t1 - t0).count();

                t0 = high_resolution_clock::now();
                dListOps += dfsList(g);
                t1 = high_resolution_clock::now();
                dListMs += duration<double, milli>(t1 - t0).count();

                // E2
                Metrics pa = primArray(g);
                Metrics ph = primHeap(g);
                pArrSum.timeMs += pa.timeMs; pArrSum.ops += pa.ops;
                pHeapSum.timeMs += ph.timeMs; pHeapSum.ops += ph.ops;

                // E3
                Metrics da = dijkstraArray(g);
                Metrics dh = dijkstraHeap(g);
                dArrSum.timeMs += da.timeMs; dArrSum.ops += da.ops;
                dHeapSum.timeMs += dh.timeMs; dHeapSum.ops += dh.ops;
            }

            f1 << V << "," << d << ","
                << (bMatMs / NUM_RUNS) << "," << (bMatOps / NUM_RUNS) << ","
                << (bListMs / NUM_RUNS) << "," << (bListOps / NUM_RUNS) << ","
                << (dMatMs / NUM_RUNS) << "," << (dMatOps / NUM_RUNS) << ","
                << (dListMs / NUM_RUNS) << "," << (dListOps / NUM_RUNS) << "\n";

            f2 << V << "," << d << ","
                << (pArrSum.timeMs / NUM_RUNS) << "," << (pArrSum.ops / NUM_RUNS) << ","
                << (pHeapSum.timeMs / NUM_RUNS) << "," << (pHeapSum.ops / NUM_RUNS) << "\n";

            f3 << V << "," << d << ","
                << (dArrSum.timeMs / NUM_RUNS) << "," << (dArrSum.ops / NUM_RUNS) << ","
                << (dHeapSum.timeMs / NUM_RUNS) << "," << (dHeapSum.ops / NUM_RUNS) << "\n";

            cout << "V=" << V << " d=" << d
                << " | BFS(Mat/List)=" << (bMatMs / NUM_RUNS) << "/" << (bListMs / NUM_RUNS) << "ms"
                << " | Prim(Arr/Heap)=" << (pArrSum.timeMs / NUM_RUNS) << "/" << (pHeapSum.timeMs / NUM_RUNS) << "ms"
                << " | Dijk(Arr/Heap)=" << (dArrSum.timeMs / NUM_RUNS) << "/" << (dHeapSum.timeMs / NUM_RUNS) << "ms\n";
        }
    }
    f1.close(); f2.close(); f3.close();

    // --- E4: Crossover Density at V = 2000 ---
    cout << "\n=== RUNNING E4 (V = 2000, d from 0.001 to 1.0) ===\n";
    ofstream f4("e4.csv");
    f4 << "d,prim_arr_ms,prim_heap_ms,dijk_arr_ms,dijk_heap_ms\n";
    vector<double> e4Densities = { 0.001, 0.005, 0.01, 0.02, 0.05, 0.1, 0.15, 0.2, 0.3, 0.5, 0.75, 1.0 };
    double primCross = -1.0, dijkCross = -1.0;

    for (double d : e4Densities)
    {
        double paMs = 0, phMs = 0, daMs = 0, dhMs = 0;
        for (int r = 0; r < NUM_RUNS; ++r)
        {
            RandomGraph g = generateConnectedGraph(2000, d, rng);
            paMs += primArray(g).timeMs;
            phMs += primHeap(g).timeMs;
            daMs += dijkstraArray(g).timeMs;
            dhMs += dijkstraHeap(g).timeMs;
        }
        paMs /= NUM_RUNS; phMs /= NUM_RUNS;
        daMs /= NUM_RUNS; dhMs /= NUM_RUNS;

        if (primCross < 0 && phMs > paMs)
        {
            primCross = d;
        }
        if (dijkCross < 0 && dhMs > daMs)
        {
            dijkCross = d;
        }

        f4 << d << "," << paMs << "," << phMs << "," << daMs << "," << dhMs << "\n";
        cout << "d=" << d << " | Prim(Arr/Heap)=" << paMs << "/" << phMs
            << "ms | Dijk(Arr/Heap)=" << daMs << "/" << dhMs << "ms\n";
    }
    cout << "Measured Prim Crossover d ~ " << primCross
        << " | Measured Dijkstra Crossover d ~ " << dijkCross << "\n";
    f4.close();

    // --- E5: Decrease-Key Calls at V = 1000 ---
    cout << "\n=== RUNNING E5 (V = 1000, Decrease-Key Calls vs Theory) ===\n";
    ofstream f5("e5.csv");
    f5 << "d,E,prim_dk,dijk_dk,theory_worst_E\n";
    vector<double> e5Densities = { 0.01, 0.1, 0.5 };

    for (double d : e5Densities)
    {
        long long pDK = 0, dDK = 0, E_actual = 0;
        for (int r = 0; r < NUM_RUNS; ++r)
        {
            RandomGraph g = generateConnectedGraph(1000, d, rng);
            E_actual = g.E;
            pDK += primHeap(g).decreaseKeys;
            dDK += dijkstraHeap(g).decreaseKeys;
        }
        pDK /= NUM_RUNS;
        dDK /= NUM_RUNS;

        f5 << d << "," << E_actual << "," << pDK << "," << dDK << "," << E_actual << "\n";
        cout << "d=" << d << " (E=" << E_actual << ")"
            << " | Prim DK=" << pDK
            << " | Dijkstra DK=" << dDK
            << " | Theory Worst-Case O(E)=" << E_actual << "\n";
    }
    f5.close();

    // --- E6: Word Ladder (5 word lists from 5,000 to 50,000 words) ---
    cout << "\n=== RUNNING E6 (Word Ladder Queue Pops: 5,000 to 50,000 words) ===\n";
    ofstream f6("e6.csv");
    f6 << "N,plain_ms,plain_pops,bi_ms,bi_pops\n";
    vector<int> wordCounts = { 5000, 12000, 25000, 38000, 50000 };

    for (int N : wordCounts)
    {
        double plainMs = 0, biMs = 0;
        long long plainPops = 0, biPops = 0;

        for (int r = 0; r < NUM_RUNS; ++r)
        {
            string bW, eW;
            vector<string> dict = buildWordDict(N, 5, 10, bW, eW, rng);

            long long p1 = 0, p2 = 0;
            auto t0 = high_resolution_clock::now();
            wordLadderPlain(bW, eW, dict, p1);
            auto t1 = high_resolution_clock::now();
            plainMs += duration<double, milli>(t1 - t0).count();
            plainPops += p1;

            t0 = high_resolution_clock::now();
            wordLadderBi(bW, eW, dict, p2);
            t1 = high_resolution_clock::now();
            biMs += duration<double, milli>(t1 - t0).count();
            biPops += p2;
        }

        f6 << N << "," << (plainMs / NUM_RUNS) << "," << (plainPops / NUM_RUNS)
            << "," << (biMs / NUM_RUNS) << "," << (biPops / NUM_RUNS) << "\n";

        cout << "N=" << N
            << " | Plain BFS: " << (plainPops / NUM_RUNS) << " pops (" << (plainMs / NUM_RUNS) << " ms)"
            << " | Bi-BFS: " << (biPops / NUM_RUNS) << " pops (" << (biMs / NUM_RUNS) << " ms)\n";
    }
    f6.close();

    cout << "\nDone! Exported e1.csv through e6.csv.\n";
    return 0;
}