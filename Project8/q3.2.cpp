#include <iostream>
#include <vector>

using namespace std;

int minVal(int a, int b)
{
    return (a < b) ? a : b;
}

struct EdgeInfo
{
    int u;
    int v;
    int w;
    int origIdx;
};

struct DSU
{
    vector<int> parent;
    vector<int> sz;

    DSU(int n) : parent(n), sz(n, 1)
    {
        for (int i = 0; i < n; ++i)
        {
            parent[i] = i;
        }
    }

    int find(int x)
    {
        while (parent[x] != x)
        {
            parent[x] = parent[parent[x]];
            x = parent[x];
        }
        return x;
    }

    bool unite(int a, int b)
    {
        int ra = find(a);
        int rb = find(b);
        if (ra == rb)
        {
            return false;
        }
        if (sz[ra] < sz[rb])
        {
            int tmp = ra;
            ra = rb;
            rb = tmp;
        }
        parent[rb] = ra;
        sz[ra] += sz[rb];
        return true;
    }
};

// Insertion sort edges by weight ascending (avoids <algorithm>)
void sortEdgesByWeight(vector<EdgeInfo>& list)
{
    int m = (int)list.size();
    for (int i = 1; i < m; ++i)
    {
        EdgeInfo key = list[i];
        int j = i - 1;
        while (j >= 0 && list[j].w > key.w)
        {
            list[j + 1] = list[j];
            --j;
        }
        list[j + 1] = key;
    }
}

struct AdjEdge
{
    int to;
    int edgeOrigIdx;
    int multiEdgeId;
};

void findBridgesDFS(int u, int parentMultiId, const vector<vector<AdjEdge>>& adj,
    vector<int>& disc, vector<int>& low, int& timer,
    vector<bool>& isCritical)
{
    disc[u] = low[u] = timer++;

    for (const AdjEdge& e : adj[u])
    {
        if (e.multiEdgeId == parentMultiId)
        {
            continue;
        }

        int v = e.to;
        if (disc[v] == -1)
        {
            findBridgesDFS(v, e.multiEdgeId, adj, disc, low, timer, isCritical);
            low[u] = minVal(low[u], low[v]);

            // If this edge is a bridge in the contracted multigraph, it is CRITICAL
            if (low[v] > disc[u])
            {
                isCritical[e.edgeOrigIdx] = true;
            }
        }
        else
        {
            low[u] = minVal(low[u], disc[v]);
        }
    }
}

// Required function signature
vector<vector<int>> findCriticalAndPseudoCriticalEdges(int n, vector<vector<int>>& edges)
{
    int m = (int)edges.size();
    vector<EdgeInfo> sortedEdges(m);
    for (int i = 0; i < m; ++i)
    {
        sortedEdges[i] = { edges[i][0], edges[i][1], edges[i][2], i };
    }

    sortEdgesByWeight(sortedEdges);

    DSU dsu(n);
    vector<bool> isCritical(m, false);
    vector<bool> isPseudo(m, false);

    // Reusable mapping arrays for compressing DSU roots into [0 .. compCount-1]
    vector<int> rootToComp(n, -1);
    vector<int> usedRoots;

    int i = 0;
    while (i < m)
    {
        int j = i;
        while (j < m && sortedEdges[j].w == sortedEdges[i].w)
        {
            j++;
        }

        // Batch [i .. j-1] contains all edges of identical weight w
        usedRoots.clear();
        for (int k = i; k < j; ++k)
        {
            int ru = dsu.find(sortedEdges[k].u);
            int rv = dsu.find(sortedEdges[k].v);

            // Edges already inside the same DSU component violate the cycle property (never in any MST)
            if (ru == rv)
            {
                continue;
            }

            // Otherwise, this edge crosses a valid cut at weight w -> candidate for at least one MST
            isPseudo[sortedEdges[k].origIdx] = true;

            if (rootToComp[ru] == -1)
            {
                rootToComp[ru] = (int)usedRoots.size();
                usedRoots.push_back(ru);
            }
            if (rootToComp[rv] == -1)
            {
                rootToComp[rv] = (int)usedRoots.size();
                usedRoots.push_back(rv);
            }
        }

        int compCount = (int)usedRoots.size();
        vector<vector<AdjEdge>> adj(compCount);
        int multiEdgeCounter = 0;

        for (int k = i; k < j; ++k)
        {
            int ru = dsu.find(sortedEdges[k].u);
            int rv = dsu.find(sortedEdges[k].v);
            if (ru == rv)
            {
                continue;
            }

            int cu = rootToComp[ru];
            int cv = rootToComp[rv];
            int id = multiEdgeCounter++;

            adj[cu].push_back({ cv, sortedEdges[k].origIdx, id });
            adj[cv].push_back({ cu, sortedEdges[k].origIdx, id });
        }

        // Find bridges in the contracted multigraph of weight-w edges
        vector<int> disc(compCount, -1);
        vector<int> low(compCount, -1);
        int timer = 0;
        for (int c = 0; c < compCount; ++c)
        {
            if (disc[c] == -1)
            {
                findBridgesDFS(c, -1, adj, disc, low, timer, isCritical);
            }
        }

        // Reset rootToComp and merge all edges of weight w into the DSU
        for (int r : usedRoots)
        {
            rootToComp[r] = -1;
        }
        for (int k = i; k < j; ++k)
        {
            dsu.unite(sortedEdges[k].u, sortedEdges[k].v);
        }

        i = j;
    }

    vector<int> criticalList;
    vector<int> pseudoList;
    for (int idx = 0; idx < m; ++idx)
    {
        if (isCritical[idx])
        {
            criticalList.push_back(idx);
        }
        else if (isPseudo[idx])
        {
            pseudoList.push_back(idx);
        }
    }

    return { criticalList, pseudoList };
}

void printResult(const string& label, const vector<vector<int>>& res)
{
    cout << label << " -> [[";
    for (size_t i = 0; i < res[0].size(); ++i)
    {
        cout << res[0][i] << (i + 1 < res[0].size() ? "," : "");
    }
    cout << "],[";
    for (size_t i = 0; i < res[1].size(); ++i)
    {
        cout << res[1][i] << (i + 1 < res[1].size() ? "," : "");
    }
    cout << "]]\n";
}

int main()
{
    vector<vector<int>> edges1 = { {0, 1, 1}, {1, 2, 1}, {2, 0, 1}, {2, 3, 2} };
    printResult("Example 1 (Expected: [[3],[0,1,2]])", findCriticalAndPseudoCriticalEdges(4, edges1));

    vector<vector<int>> edges2 = { {0, 1, 1}, {1, 2, 2}, {0, 2, 5} };
    printResult("Example 2 (Expected: [[0,1],[]]) ", findCriticalAndPseudoCriticalEdges(3, edges2));

    return 0;
}