#include <iostream>
#include <vector>
using namespace std;
int absVal(int x)
{
    return (x < 0) ? -x : x;
}

int manhattanDist(const vector<int>& a, const vector<int>& b)
{
    return absVal(a[0] - b[0]) + absVal(a[1] - b[1]);
}

// 1. Plain Array Prim's Algorithm: O(n^2) time, O(n) space
int minCostConnectPointsArray(vector<vector<int>>& points)
{
    int n = (int)points.size();
    const int INF = 1000000000;

    vector<int> minDist(n, INF);
    vector<bool> inMST(n, false);
    minDist[0] = 0;

    int totalCost = 0;

    for (int step = 0; step < n; ++step)
    {
        int u = -1;
        for (int i = 0; i < n; ++i)
        {
            if (!inMST[i] && (u == -1 || minDist[i] < minDist[u]))
            {
                u = i;
            }
        }

        inMST[u] = true;
        totalCost += minDist[u];

        // Compute distances on the fly without storing n^2 edges
        for (int v = 0; v < n; ++v)
        {
            if (!inMST[v])
            {
                int d = manhattanDist(points[u], points[v]);
                if (d < minDist[v])
                {
                    minDist[v] = d;
                }
            }
        }
    }

    return totalCost;
}

// Custom Binary Min-Heap for Prim's (avoids <queue>)
struct HeapNode
{
    int cost;
    int vertex;
};

struct MinHeap
{
    vector<HeapNode> data;

    bool empty() const
    {
        return data.empty();
    }

    void push(int cost, int vertex)
    {
        data.push_back({ cost, vertex });
        int idx = (int)data.size() - 1;
        while (idx > 0)
        {
            int parent = (idx - 1) / 2;
            if (data[idx].cost < data[parent].cost)
            {
                HeapNode temp = data[idx];
                data[idx] = data[parent];
                data[parent] = temp;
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

            if (left < n && data[left].cost < data[smallest].cost)
            {
                smallest = left;
            }
            if (right < n && data[right].cost < data[smallest].cost)
            {
                smallest = right;
            }

            if (smallest != idx)
            {
                HeapNode temp = data[idx];
                data[idx] = data[smallest];
                data[smallest] = temp;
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

// 2. Min-Heap Prim's Algorithm: O(n^2 log n) time, O(n^2) worst-case heap space
int minCostConnectPointsHeap(vector<vector<int>>& points)
{
    int n = (int)points.size();
    const int INF = 1000000000;

    vector<int> bestDist(n, INF);
    vector<bool> inMST(n, false);
    MinHeap pq;

    bestDist[0] = 0;
    pq.push(0, 0);

    int totalCost = 0;
    int nodesAdded = 0;

    while (!pq.empty() && nodesAdded < n)
    {
        HeapNode curr = pq.pop();
        int d = curr.cost;
        int u = curr.vertex;

        if (inMST[u])
        {
            continue;
        }

        inMST[u] = true;
        totalCost += d;
        nodesAdded++;

        for (int v = 0; v < n; ++v)
        {
            if (!inMST[v])
            {
                int w = manhattanDist(points[u], points[v]);
                if (w < bestDist[v])
                {
                    bestDist[v] = w;
                    pq.push(w, v);
                }
            }
        }
    }

    return totalCost;
}

int main()
{
    vector<vector<int>> ex1 = { {0, 0}, {1, 1}, {1, 0}, {5, 5} };
    cout << "Example 1 (Expected: 10):\n";
    cout << "  Array Prim's: " << minCostConnectPointsArray(ex1) << "\n";
    cout << "  Heap Prim's:  " << minCostConnectPointsHeap(ex1) << "\n\n";

    vector<vector<int>> ex2 = { {0, 0}, {3, 0}, {0, 4} };
    cout << "Example 2 (Expected: 7):\n";
    cout << "  Array Prim's: " << minCostConnectPointsArray(ex2) << "\n";
    cout << "  Heap Prim's:  " << minCostConnectPointsHeap(ex2) << "\n";

    return 0;
}