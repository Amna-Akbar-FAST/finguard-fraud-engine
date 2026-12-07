#include <iostream>
#include <vector>
#include <string>

using namespace std;

const int INF = 1000000000;

struct Edge
{
    int to;
    int weight;
};

struct HeapNode
{
    int dist;
    int vertex;
};

// Custom Binary Min-Heap (avoids <queue>)
struct MinHeap
{
    vector<HeapNode> data;

    bool empty() const
    {
        return data.empty();
    }

    void push(int dist, int vertex)
    {
        data.push_back({ dist, vertex });
        int idx = (int)data.size() - 1;
        while (idx > 0)
        {
            int parent = (idx - 1) / 2;
            if (data[idx].dist < data[parent].dist)
            {
                HeapNode tmp = data[idx];
                data[idx] = data[parent];
                data[parent] = tmp;
                idx = parent;
            }
            else
            {
                break;
            }
        }
    }

    HeapNode pop()
    {
        HeapNode topNode = data[0];
        data[0] = data.back();
        data.pop_back();

        int n = (int)data.size();
        int idx = 0;
        while (true)
        {
            int left = 2 * idx + 1;
            int right = 2 * idx + 2;
            int smallest = idx;

            if (left < n && data[left].dist < data[smallest].dist)
            {
                smallest = left;
            }
            if (right < n && data[right].dist < data[smallest].dist)
            {
                smallest = right;
            }

            if (smallest != idx)
            {
                HeapNode tmp = data[idx];
                data[idx] = data[smallest];
                data[smallest] = tmp;
                idx = smallest;
            }
            else
            {
                break;
            }
        }
        return topNode;
    }
};

// Heap-based Dijkstra (supports both 0-indexed and 1-indexed graphs)
// Refuses to run if any negative edge weight is encountered
bool runDijkstra(int n, int startNode, bool oneIndexed,
    const vector<vector<int>>& edges,
    vector<int>& dist, vector<int>& parent)
{
    int offset = oneIndexed ? 1 : 0;
    vector<vector<Edge>> adj(n);

    for (const auto& e : edges)
    {
        int u = e[0] - offset;
        int v = e[1] - offset;
        int w = e[2];

        if (w < 0)
        {
            cerr << "Error: Negative edge weight (" << w
                << ") detected on edge (" << e[0] << " -> " << e[1]
                << "). Dijkstra's algorithm refuses to run on negative weights.\n";
            return false;
        }

        adj[u].push_back({ v, w });
    }

    int src = startNode - offset;
    dist.assign(n, INF);
    parent.assign(n, -1);

    MinHeap pq;
    dist[src] = 0;
    pq.push(0, src);

    while (!pq.empty())
    {
        HeapNode curr = pq.pop();
        int d = curr.dist;
        int u = curr.vertex;

        if (d > dist[u])
        {
            continue;
        }

        for (const Edge& edge : adj[u])
        {
            int v = edge.to;
            int w = edge.weight;
            if (dist[u] + w < dist[v])
            {
                dist[v] = dist[u] + w;
                parent[v] = u;
                pq.push(dist[v], v);
            }
        }
    }

    return true;
}

// Helper to print dist[] and full shortest paths for G4
void printDijkstraDetails(int n, int src, const vector<int>& dist,
    const vector<int>& parent, const vector<string>& names)
{
    cout << "Dijkstra Results from " << names[src] << ":\n";
    for (int v = 0; v < n; ++v)
    {
        cout << "  To " << names[v] << ": dist = ";
        if (dist[v] == INF)
        {
            cout << "INF (Unreachable)\n";
            continue;
        }
        cout << dist[v] << " | Path: ";

        // Reconstruct path from v back to src
        vector<int> path;
        int curr = v;
        while (curr != -1)
        {
            path.push_back(curr);
            curr = parent[curr];
        }

        for (int i = (int)path.size() - 1; i >= 0; --i)
        {
            cout << names[path[i]] << (i > 0 ? " -> " : "");
        }
        cout << "\n";
    }
}

// Required function signature for Network Delay Time (nodes numbered 1 to n)
int networkDelayTime(vector<vector<int>>& times, int n, int k)
{
    vector<int> dist, parent;
    if (!runDijkstra(n, k, true, times, dist, parent))
    {
        return -1;
    }

    int maxDelay = 0;
    for (int i = 0; i < n; ++i)
    {
        if (dist[i] == INF)
        {
            return -1;
        }
        if (dist[i] > maxDelay)
        {
            maxDelay = dist[i];
        }
    }
    return maxDelay;
}

int main()
{
    // 1. Example 1 (1-indexed: n = 4, k = 1)
    vector<vector<int>> ex1 = { {1, 2, 5}, {1, 3, 2}, {3, 2, 1}, {2, 4, 3} };
    cout << "Example 1 (Expected: 6): " << networkDelayTime(ex1, 4, 1) << "\n";

    // 2. Example 2 (1-indexed: n = 3, k = 2)
    vector<vector<int>> ex2 = { {2, 1, 4} };
    cout << "Example 2 (Expected: -1): " << networkDelayTime(ex2, 3, 2) << "\n\n";

    // 3. Negative weight guard check
    cout << "Negative Weight Guard Test:\n";
    vector<vector<int>> negTest = { {1, 2, 4}, {2, 3, -2} };
    networkDelayTime(negTest, 3, 1);
    cout << "\n";

    // 4. Placeholder for G4 from Question 11 (replace edges/names with your G4 diagram)
    /*
    vector<string> g4Names = {"S", "A", "B", "C", "D"};
    vector<vector<int>> g4Edges = {
        {0, 1, 4}, {0, 2, 2}, {2, 1, 1}, {1, 3, 5}, {2, 3, 8}, {3, 4, 3}
    };
    vector<int> distG4, parentG4;
    if (runDijkstra((int)g4Names.size(), 0, false, g4Edges, distG4, parentG4))
    {
        printDijkstraDetails((int)g4Names.size(), 0, distG4, parentG4, g4Names);
    }
    */

    return 0;
}