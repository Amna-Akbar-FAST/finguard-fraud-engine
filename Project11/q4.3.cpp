#include <iostream>
#include <vector>

using namespace std;

struct Edge
{
    int to;
    long long time;
};

struct HeapNode
{
    long long dist;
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

    void push(long long dist, int vertex)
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

// Required function signature
int countPaths(int n, vector<vector<int>>& roads)
{
    const long long MOD = 1000000007LL;
    const long long INF = 1000000000000000000LL; // 1e18 (safe for 64-bit sums)

    vector<vector<Edge>> adj(n);
    for (const auto& r : roads)
    {
        int u = r[0];
        int v = r[1];
        long long t = r[2];
        adj[u].push_back({ v, t });
        adj[v].push_back({ u, t });
    }

    vector<long long> dist(n, INF);
    vector<long long> ways(n, 0);
    MinHeap pq;

    dist[0] = 0;
    ways[0] = 1;
    pq.push(0, 0);

    while (!pq.empty())
    {
        HeapNode curr = pq.pop();
        long long d = curr.dist;
        int u = curr.vertex;

        // Ignore stale heap entries
        if (d > dist[u])
        {
            continue;
        }

        for (const Edge& e : adj[u])
        {
            int v = e.to;
            long long newDist = d + e.time;

            if (newDist < dist[v])
            {
                // Found a strictly shorter route to v: overwrite dist[v] and reset ways[v]
                dist[v] = newDist;
                ways[v] = ways[u];
                pq.push(newDist, v);
            }
            else if (newDist == dist[v])
            {
                // Found another route tying the shortest distance: add ways[u]
                ways[v] = (ways[v] + ways[u]) % MOD;
            }
        }
    }

    return (int)(ways[n - 1] % MOD);
}

int main()
{
    vector<vector<int>> roads1 = {
        {0, 1, 1}, {0, 2, 1}, {1, 3, 2}, {2, 3, 2}, {1, 2, 5}
    };
    cout << "Example 1 (Expected: 2): " << countPaths(4, roads1) << "\n";

    vector<vector<int>> roads2 = {};
    cout << "Example 2 (Expected: 1): " << countPaths(1, roads2) << "\n";

    return 0;
}