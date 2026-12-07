#include <iostream>
#include <vector>
#include <string>
#include <random>

using namespace std;

const int INF = 1000000000;
const int NO_EDGE = INF;

// ============================================================================
// Part (a): Indexed Binary Min-Heap with pos[] array
// ============================================================================
struct HeapEntry
{
    int vertex;
    int key;
};

struct IndexedMinHeap
{
    vector<int> heap; // stores vertex IDs
    vector<int> pos;  // pos[v] = index of v in heap (-1 if not in heap)
    vector<int> keys; // keys[v] = current key of v

    IndexedMinHeap(int maxV) : pos(maxV, -1), keys(maxV, INF)
    {
        heap.reserve(maxV);
    }

    bool empty() const
    {
        return heap.empty();
    }

    bool contains(int v) const
    {
        return (v >= 0 && v < (int)pos.size() && pos[v] != -1);
    }

    int getKey(int v) const
    {
        return keys[v];
    }

    void swapPositions(int i, int j)
    {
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
            int parent = (idx - 1) / 2;
            if (keys[heap[idx]] < keys[heap[parent]])
            {
                swapPositions(idx, parent);
                idx = parent;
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
            int left = 2 * idx + 1;
            int right = 2 * idx + 2;
            int smallest = idx;

            if (left < n && keys[heap[left]] < keys[heap[smallest]])
            {
                smallest = left;
            }
            if (right < n && keys[heap[right]] < keys[heap[smallest]])
            {
                smallest = right;
            }

            if (smallest != idx)
            {
                swapPositions(idx, smallest);
                idx = smallest;
            }
            else
            {
                break;
            }
        }
    }

    void insert(int v, int key)
    {
        if (contains(v))
        {
            if (key < keys[v])
            {
                decreaseKey(v, key);
            }
            return;
        }
        int idx = (int)heap.size();
        heap.push_back(v);
        pos[v] = idx;
        keys[v] = key;
        siftUp(idx);
    }

    HeapEntry extractMin()
    {
        int minV = heap[0];
        int minKey = keys[minV];

        int lastV = heap.back();
        heap[0] = lastV;
        pos[lastV] = 0;
        pos[minV] = -1;
        heap.pop_back();

        if (!heap.empty())
        {
            siftDown(0);
        }

        return { minV, minKey };
    }

    void decreaseKey(int v, int newKey)
    {
        if (!contains(v) || newKey >= keys[v])
        {
            return;
        }
        keys[v] = newKey;
        siftUp(pos[v]);
    }
};

// Verify IndexedMinHeap on 100 random inputs + explicit decreaseKey tests
void testMinHeap()
{
    mt19937 rng(42);
    for (int t = 0; t < 100; ++t)
    {
        int n = (rng() % 50) + 10;
        IndexedMinHeap pq(n);
        vector<int> expected(n);

        for (int v = 0; v < n; ++v)
        {
            int k = (int)(rng() % 10000);
            expected[v] = k;
            pq.insert(v, k);
        }

        // Perform random decreaseKey operations
        for (int op = 0; op < n / 2; ++op)
        {
            int v = (int)(rng() % n);
            int dec = (int)(rng() % 500) + 1;
            expected[v] -= dec;
            pq.decreaseKey(v, expected[v]);
        }

        int prev = -2147483647;
        int extractedCount = 0;
        while (!pq.empty())
        {
            HeapEntry e = pq.extractMin();
            if (e.key < prev || e.key != expected[e.vertex])
            {
                cerr << "MinHeap test failed on trial " << t << "!\n";
                return;
            }
            prev = e.key;
            extractedCount++;
        }
        if (extractedCount != n)
        {
            cerr << "MinHeap count mismatch on trial " << t << "!\n";
            return;
        }
    }
    cout << "[Startup Self-Test] IndexedMinHeap passed 100/100 random insert/decreaseKey/extractMin tests.\n";
}

// ============================================================================
// Part (b) & (c): Adaptive Graph System with Hysteresis & Caching
// ============================================================================
struct AdjEdge
{
    int to;
    int weight;
};

class AdaptiveGraph
{
private:
    int V;
    int E;
    double d;
    bool usingMatrix; // false = Adjacency List, true = Adjacency Matrix
    bool hasNegativeWeight;

    vector<vector<AdjEdge>> adj;
    vector<vector<int>> mat;

    // Status & Cache tracking
    string lastAlgorithm;
    bool mstCacheValid;
    int cachedMstCost;
    vector<int> cachedMstParent;

    bool spCacheValid;
    int cachedSpSrc;
    vector<int> cachedSpDist;
    vector<int> cachedSpParent;

    void invalidateCache()
    {
        mstCacheValid = false;
        spCacheValid = false;
    }

    void recomputeNegativeFlag()
    {
        hasNegativeWeight = false;
        if (usingMatrix)
        {
            for (int u = 0; u < V; ++u)
            {
                for (int v = 0; v < V; ++v)
                {
                    if (mat[u][v] != NO_EDGE && mat[u][v] < 0)
                    {
                        hasNegativeWeight = true;
                        return;
                    }
                }
            }
        }
        else
        {
            for (int u = 0; u < V; ++u)
            {
                for (const AdjEdge& e : adj[u])
                {
                    if (e.weight < 0)
                    {
                        hasNegativeWeight = true;
                        return;
                    }
                }
            }
        }
    }

    // Conversion: Adjacency List -> Adjacency Matrix
    void listToMatrix()
    {
        mat.assign(V, vector<int>(V, NO_EDGE));
        for (int u = 0; u < V; ++u)
        {
            for (const AdjEdge& e : adj[u])
            {
                mat[u][e.to] = e.weight;
            }
        }
        adj.clear();
        usingMatrix = true;
        cout << "  [Adaptive Switch] Density d = " << d << " > 0.50 -> Converted List to Matrix.\n";
    }

    // Conversion: Adjacency Matrix -> Adjacency List
    void matrixToList()
    {
        adj.assign(V, vector<AdjEdge>());
        for (int u = 0; u < V; ++u)
        {
            for (int v = 0; v < V; ++v)
            {
                if (mat[u][v] != NO_EDGE)
                {
                    adj[u].push_back({ v, mat[u][v] });
                }
            }
        }
        mat.clear();
        usingMatrix = false;
        cout << "  [Adaptive Switch] Density d = " << d << " < 0.30 -> Converted Matrix to List.\n";
    }

    void updateDensityAndCheckSwitch()
    {
        if (V <= 1)
        {
            d = 0.0;
        }
        else
        {
            long long maxEdges = 1LL * V * (V - 1) / 2;
            d = (double)E / (double)maxEdges;
        }

        // Hysteresis rule: list while d < 0.30, matrix once d > 0.50, otherwise keep current
        if (!usingMatrix && d > 0.50)
        {
            listToMatrix();
        }
        else if (usingMatrix && d < 0.30)
        {
            matrixToList();
        }
    }

    // --- Prim Implementations (Array & Heap) ---
    int runPrimArray(vector<int>& parent) const
    {
        vector<int> key(V, INF);
        vector<bool> inMST(V, false);
        parent.assign(V, -1);
        key[0] = 0;

        int totalCost = 0;
        for (int step = 0; step < V; ++step)
        {
            int u = -1;
            for (int i = 0; i < V; ++i)
            {
                if (!inMST[i] && (u == -1 || key[i] < key[u]))
                {
                    u = i;
                }
            }
            if (u == -1 || key[u] == INF)
            {
                return -1; // Disconnected
            }
            inMST[u] = true;
            totalCost += key[u];

            for (int v = 0; v < V; ++v)
            {
                int w = usingMatrix ? mat[u][v] : getWeightFromList(u, v);
                if (w != NO_EDGE && !inMST[v] && w < key[v])
                {
                    key[v] = w;
                    parent[v] = u;
                }
            }
        }
        return totalCost;
    }

    int runPrimHeap(vector<int>& parent) const
    {
        vector<bool> inMST(V, false);
        parent.assign(V, -1);
        IndexedMinHeap pq(V);
        pq.insert(0, 0);

        int totalCost = 0;
        int visitedCount = 0;

        while (!pq.empty())
        {
            HeapEntry curr = pq.extractMin();
            int u = curr.vertex;
            inMST[u] = true;
            totalCost += curr.key;
            visitedCount++;

            if (usingMatrix)
            {
                for (int v = 0; v < V; ++v)
                {
                    int w = mat[u][v];
                    if (w != NO_EDGE && !inMST[v])
                    {
                        if (!pq.contains(v))
                        {
                            parent[v] = u;
                            pq.insert(v, w);
                        }
                        else if (w < pq.getKey(v))
                        {
                            parent[v] = u;
                            pq.decreaseKey(v, w);
                        }
                    }
                }
            }
            else
            {
                for (const AdjEdge& e : adj[u])
                {
                    int v = e.to;
                    int w = e.weight;
                    if (!inMST[v])
                    {
                        if (!pq.contains(v))
                        {
                            parent[v] = u;
                            pq.insert(v, w);
                        }
                        else if (w < pq.getKey(v))
                        {
                            parent[v] = u;
                            pq.decreaseKey(v, w);
                        }
                    }
                }
            }
        }

        if (visitedCount < V)
        {
            return -1; // Disconnected
        }
        return totalCost;
    }

    // --- Dijkstra Implementations (Array & Heap) ---
    void runDijkstraArray(int src, vector<int>& dist, vector<int>& parent) const
    {
        dist.assign(V, INF);
        parent.assign(V, -1);
        vector<bool> vis(V, false);
        dist[src] = 0;

        for (int step = 0; step < V; ++step)
        {
            int u = -1;
            for (int i = 0; i < V; ++i)
            {
                if (!vis[i] && (u == -1 || dist[i] < dist[u]))
                {
                    u = i;
                }
            }
            if (u == -1 || dist[u] == INF)
            {
                break;
            }
            vis[u] = true;

            for (int v = 0; v < V; ++v)
            {
                int w = usingMatrix ? mat[u][v] : getWeightFromList(u, v);
                if (w != NO_EDGE && !vis[v] && dist[u] + w < dist[v])
                {
                    dist[v] = dist[u] + w;
                    parent[v] = u;
                }
            }
        }
    }

    void runDijkstraHeap(int src, vector<int>& dist, vector<int>& parent) const
    {
        dist.assign(V, INF);
        parent.assign(V, -1);
        vector<bool> vis(V, false);
        IndexedMinHeap pq(V);

        dist[src] = 0;
        pq.insert(src, 0);

        while (!pq.empty())
        {
            HeapEntry curr = pq.extractMin();
            int u = curr.vertex;
            vis[u] = true;

            if (usingMatrix)
            {
                for (int v = 0; v < V; ++v)
                {
                    int w = mat[u][v];
                    if (w != NO_EDGE && !vis[v] && dist[u] + w < dist[v])
                    {
                        dist[v] = dist[u] + w;
                        parent[v] = u;
                        if (!pq.contains(v))
                        {
                            pq.insert(v, dist[v]);
                        }
                        else
                        {
                            pq.decreaseKey(v, dist[v]);
                        }
                    }
                }
            }
            else
            {
                for (const AdjEdge& e : adj[u])
                {
                    int v = e.to;
                    int w = e.weight;
                    if (!vis[v] && dist[u] + w < dist[v])
                    {
                        dist[v] = dist[u] + w;
                        parent[v] = u;
                        if (!pq.contains(v))
                        {
                            pq.insert(v, dist[v]);
                        }
                        else
                        {
                            pq.decreaseKey(v, dist[v]);
                        }
                    }
                }
            }
        }
    }

    int getWeightFromList(int u, int v) const
    {
        for (const AdjEdge& e : adj[u])
        {
            if (e.to == v)
            {
                return e.weight;
            }
        }
        return NO_EDGE;
    }

    void dfsHelper(int u, vector<bool>& vis) const
    {
        vis[u] = true;
        cout << u << " ";
        if (usingMatrix)
        {
            for (int v = 0; v < V; ++v)
            {
                if (mat[u][v] != NO_EDGE && !vis[v])
                {
                    dfsHelper(v, vis);
                }
            }
        }
        else
        {
            for (const AdjEdge& e : adj[u])
            {
                if (!vis[e.to])
                {
                    dfsHelper(e.to, vis);
                }
            }
        }
    }

public:
    AdaptiveGraph()
    {
        createGraph(0);
    }

    void createGraph(int vertices)
    {
        V = vertices;
        E = 0;
        d = 0.0;
        usingMatrix = false; // Always start with Adjacency List (d = 0 < 0.30)
        hasNegativeWeight = false;
        adj.assign(V, vector<AdjEdge>());
        mat.clear();
        lastAlgorithm = "None";
        invalidateCache();
    }

    bool isCreated() const
    {
        return V > 0;
    }

    void addEdge(int u, int v, int w)
    {
        if (u < 0 || u >= V || v < 0 || v >= V || u == v)
        {
            cout << "Invalid vertices! Must be distinct in [0, " << V - 1 << "].\n";
            return;
        }

        if (usingMatrix)
        {
            bool isNew = (mat[u][v] == NO_EDGE);
            mat[u][v] = w;
            mat[v][u] = w;
            if (isNew)
            {
                E++;
            }
        }
        else
        {
            bool updated = false;
            for (AdjEdge& e : adj[u])
            {
                if (e.to == v)
                {
                    e.weight = w;
                    updated = true;
                    break;
                }
            }
            if (updated)
            {
                for (AdjEdge& e : adj[v])
                {
                    if (e.to == u)
                    {
                        e.weight = w;
                        break;
                    }
                }
            }
            else
            {
                adj[u].push_back({ v, w });
                adj[v].push_back({ u, w });
                E++;
            }
        }

        recomputeNegativeFlag();
        invalidateCache();
        updateDensityAndCheckSwitch();
        cout << "Edge (" << u << ", " << v << ", w=" << w << ") saved. (E=" << E << ", d=" << d << ")\n";
    }

    void removeEdge(int u, int v)
    {
        if (u < 0 || u >= V || v < 0 || v >= V || u == v)
        {
            cout << "Invalid vertices!\n";
            return;
        }

        bool removed = false;
        if (usingMatrix)
        {
            if (mat[u][v] != NO_EDGE)
            {
                mat[u][v] = NO_EDGE;
                mat[v][u] = NO_EDGE;
                removed = true;
            }
        }
        else
        {
            for (size_t i = 0; i < adj[u].size(); ++i)
            {
                if (adj[u][i].to == v)
                {
                    adj[u][i] = adj[u].back();
                    adj[u].pop_back();
                    removed = true;
                    break;
                }
            }
            if (removed)
            {
                for (size_t i = 0; i < adj[v].size(); ++i)
                {
                    if (adj[v][i].to == u)
                    {
                        adj[v][i] = adj[v].back();
                        adj[v].pop_back();
                        break;
                    }
                }
            }
        }

        if (!removed)
        {
            cout << "Edge (" << u << ", " << v << ") does not exist.\n";
            return;
        }

        E--;
        recomputeNegativeFlag();
        invalidateCache();
        updateDensityAndCheckSwitch();
        cout << "Edge (" << u << ", " << v << ") removed. (E=" << E << ", d=" << d << ")\n";
    }

    void displayGraph() const
    {
        if (V == 0)
        {
            cout << "Graph is empty (V = 0).\n";
            return;
        }
        if (usingMatrix)
        {
            cout << "Current Representation: Adjacency Matrix (d = " << d << ")\n";
            for (int u = 0; u < V; ++u)
            {
                for (int v = 0; v < V; ++v)
                {
                    if (mat[u][v] == NO_EDGE)
                    {
                        cout << ". ";
                    }
                    else
                    {
                        cout << mat[u][v] << " ";
                    }
                }
                cout << "\n";
            }
        }
        else
        {
            cout << "Current Representation: Adjacency List (d = " << d << ")\n";
            for (int u = 0; u < V; ++u)
            {
                cout << u << ": ";
                for (const AdjEdge& e : adj[u])
                {
                    cout << "(" << e.to << ", w=" << e.weight << ") ";
                }
                cout << "\n";
            }
        }
    }

    void runTraversal(int type, int src)
    {
        if (src < 0 || src >= V)
        {
            cout << "Invalid start vertex.\n";
            return;
        }

        if (type == 1)
        {
            lastAlgorithm = usingMatrix ? "BFS (Matrix)" : "BFS (List)";
            vector<bool> vis(V, false);
            vector<int> q;
            int head = 0;
            vis[src] = true;
            q.push_back(src);

            cout << "BFS Order from " << src << ": ";
            while (head < (int)q.size())
            {
                int u = q[head++];
                cout << u << " ";
                if (usingMatrix)
                {
                    for (int v = 0; v < V; ++v)
                    {
                        if (mat[u][v] != NO_EDGE && !vis[v])
                        {
                            vis[v] = true;
                            q.push_back(v);
                        }
                    }
                }
                else
                {
                    for (const AdjEdge& e : adj[u])
                    {
                        if (!vis[e.to])
                        {
                            vis[e.to] = true;
                            q.push_back(e.to);
                        }
                    }
                }
            }
            cout << "\n";
        }
        else
        {
            lastAlgorithm = usingMatrix ? "DFS (Matrix)" : "DFS (List)";
            vector<bool> vis(V, false);
            cout << "DFS Order from " << src << ": ";
            dfsHelper(src, vis);
            cout << "\n";
        }
    }

    void computeMST()
    {
        if (V == 0)
        {
            cout << "Create a graph first.\n";
            return;
        }

        if (mstCacheValid)
        {
            cout << "[Cache Hit] Returning cached MST result (" << lastAlgorithm << "):\n";
        }
        else
        {
            vector<int> pArray, pHeap;
            int costArray = runPrimArray(pArray);
            int costHeap = runPrimHeap(pHeap);

            // Verify both Prim versions produce identical total MST cost
            if (costArray != costHeap)
            {
                cerr << "Internal Error: Prim Array vs Heap mismatch!\n";
                return;
            }

            if (usingMatrix)
            {
                lastAlgorithm = "Prim (Array - Dense/Matrix)";
                cachedMstCost = costArray;
                cachedMstParent = pArray;
            }
            else
            {
                lastAlgorithm = "Prim (Indexed Min-Heap - Sparse/List)";
                cachedMstCost = costHeap;
                cachedMstParent = pHeap;
            }
            mstCacheValid = true;
            cout << "[Computed] Selected " << lastAlgorithm << ":\n";
        }

        if (cachedMstCost == -1)
        {
            cout << "  Graph is disconnected; no spanning tree exists.\n";
            return;
        }

        cout << "  Total MST Cost = " << cachedMstCost << "\n  MST Edges: ";
        for (int v = 1; v < V; ++v)
        {
            cout << "(" << cachedMstParent[v] << " - " << v << ") ";
        }
        cout << "\n";
    }

    void computeShortestPath(int src)
    {
        if (V == 0 || src < 0 || src >= V)
        {
            cout << "Invalid source vertex.\n";
            return;
        }

        if (hasNegativeWeight)
        {
            cout << "Error: Graph contains a negative edge weight! Dijkstra's algorithm refuses to run.\n";
            return;
        }

        if (spCacheValid && cachedSpSrc == src)
        {
            cout << "[Cache Hit] Returning cached Shortest Path result (" << lastAlgorithm << "):\n";
        }
        else
        {
            vector<int> dArray, pArray, dHeap, pHeap;
            runDijkstraArray(src, dArray, pArray);
            runDijkstraHeap(src, dHeap, pHeap);

            // Verify both Dijkstra versions produce identical distances
            if (dArray != dHeap)
            {
                cerr << "Internal Error: Dijkstra Array vs Heap mismatch!\n";
                return;
            }

            if (usingMatrix)
            {
                lastAlgorithm = "Dijkstra (Array - Dense/Matrix)";
                cachedSpDist = dArray;
                cachedSpParent = pArray;
            }
            else
            {
                lastAlgorithm = "Dijkstra (Indexed Min-Heap - Sparse/List)";
                cachedSpDist = dHeap;
                cachedSpParent = pHeap;
            }
            cachedSpSrc = src;
            spCacheValid = true;
            cout << "[Computed] Selected " << lastAlgorithm << ":\n";
        }

        for (int v = 0; v < V; ++v)
        {
            cout << "  " << src << " -> " << v << ": ";
            if (cachedSpDist[v] == INF)
            {
                cout << "INF (Unreachable)\n";
                continue;
            }
            cout << "dist = " << cachedSpDist[v] << " | path: ";
            vector<int> path;
            int cur = v;
            while (cur != -1)
            {
                path.push_back(cur);
                cur = cachedSpParent[cur];
            }
            for (int i = (int)path.size() - 1; i >= 0; --i)
            {
                cout << path[i] << (i > 0 ? " -> " : "");
            }
            cout << "\n";
        }
    }

    void printSystemStatus() const
    {
        cout << "\n--- SYSTEM STATUS ---\n";
        cout << "Vertices (V):          " << V << "\n";
        cout << "Edges (E):             " << E << "\n";
        cout << "Density (d):           " << d << "\n";
        cout << "Active Representation: " << (usingMatrix ? "Adjacency Matrix" : "Adjacency List") << "\n";
        cout << "Last Query Algorithm:  " << lastAlgorithm << "\n";
        cout << "MST Cache Valid:       " << (mstCacheValid ? "YES" : "NO") << "\n";
        cout << "Shortest Path Cache:   " << (spCacheValid ? ("YES (src=" + to_string(cachedSpSrc) + ")") : "NO") << "\n";
        cout << "---------------------\n";
    }
};

// ============================================================================
// Part (d): Menu-Driven Main Program
// ============================================================================
int main()
{
    // Run Part (a) 100-trial random heap verification first
    testMinHeap();

    AdaptiveGraph sys;
    int choice;

    while (true)
    {
        cout << "\n=========================================\n";
        cout << "1. Create graph (V)      2. Add edge (u, v, w)\n";
        cout << "3. Remove edge (u, v)    4. Display graph\n";
        cout << "5. Traversal (BFS / DFS) 6. MST (Prim only)\n";
        cout << "7. Shortest path (Dijk)  8. System status\n";
        cout << "0. Exit\n";
        cout << "=========================================\n";
        cout << "Enter choice: ";

        if (!(cin >> choice))
        {
            break;
        }

        if (choice == 0)
        {
            cout << "Exiting Adaptive Graph System.\n";
            break;
        }
        else if (choice == 1)
        {
            int V;
            cout << "Enter number of vertices V: ";
            cin >> V;
            if (V <= 0)
            {
                cout << "V must be positive.\n";
            }
            else
            {
                sys.createGraph(V);
                cout << "Created undirected weighted graph with V = " << V << " (List mode).\n";
            }
        }
        else if (choice == 2)
        {
            if (!sys.isCreated())
            {
                cout << "Create a graph first (Option 1).\n";
                continue;
            }
            int u, v, w;
            cout << "Enter u v w: ";
            cin >> u >> v >> w;
            sys.addEdge(u, v, w);
        }
        else if (choice == 3)
        {
            if (!sys.isCreated())
            {
                cout << "Create a graph first (Option 1).\n";
                continue;
            }
            int u, v;
            cout << "Enter u v: ";
            cin >> u >> v;
            sys.removeEdge(u, v);
        }
        else if (choice == 4)
        {
            sys.displayGraph();
        }
        else if (choice == 5)
        {
            if (!sys.isCreated())
            {
                cout << "Create a graph first (Option 1).\n";
                continue;
            }
            int type, src;
            cout << "Enter traversal type (1 = BFS, 2 = DFS) and start vertex: ";
            cin >> type >> src;
            sys.runTraversal(type, src);
        }
        else if (choice == 6)
        {
            sys.computeMST();
        }
        else if (choice == 7)
        {
            if (!sys.isCreated())
            {
                cout << "Create a graph first (Option 1).\n";
                continue;
            }
            int src;
            cout << "Enter source vertex: ";
            cin >> src;
            sys.computeShortestPath(src);
        }
        else if (choice == 8)
        {
            sys.printSystemStatus();
        }
        else
        {
            cout << "Invalid option. Please choose 0-8.\n";
        }
    }

    return 0;
}