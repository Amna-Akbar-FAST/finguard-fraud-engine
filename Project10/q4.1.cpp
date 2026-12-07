#include <iostream>
#include <vector>

using namespace std;

int absVal(int x)
{
    return (x < 0) ? -x : x;
}

int maxVal(int a, int b)
{
    return (a > b) ? a : b;
}

struct GridNode
{
    int effort;
    int r;
    int c;
};

// Custom Binary Min-Heap (avoids <queue>)
struct MinHeap
{
    vector<GridNode> data;

    bool empty() const
    {
        return data.empty();
    }

    void push(int effort, int r, int c)
    {
        data.push_back({ effort, r, c });
        int idx = (int)data.size() - 1;
        while (idx > 0)
        {
            int parent = (idx - 1) / 2;
            if (data[idx].effort < data[parent].effort)
            {
                GridNode tmp = data[idx];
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

    GridNode pop()
    {
        GridNode topNode = data[0];
        data[0] = data.back();
        data.pop_back();

        int n = (int)data.size();
        int idx = 0;
        while (true)
        {
            int left = 2 * idx + 1;
            int right = 2 * idx + 2;
            int smallest = idx;

            if (left < n && data[left].effort < data[smallest].effort)
            {
                smallest = left;
            }
            if (right < n && data[right].effort < data[smallest].effort)
            {
                smallest = right;
            }

            if (smallest != idx)
            {
                GridNode tmp = data[idx];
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
int minimumEffortPath(vector<vector<int>>& heights)
{
    int rows = (int)heights.size();
    int cols = (int)heights[0].size();
    const int INF = 1000000000;

    vector<vector<int>> minEffort(rows, vector<int>(cols, INF));
    MinHeap pq;

    minEffort[0][0] = 0;
    pq.push(0, 0, 0);

    int dr[4] = { -1, 1, 0, 0 };
    int dc[4] = { 0, 0, -1, 1 };

    while (!pq.empty())
    {
        GridNode curr = pq.pop();
        int eff = curr.effort;
        int r = curr.r;
        int c = curr.c;

        // Early exit once bottom-right cell is finalized
        if (r == rows - 1 && c == cols - 1)
        {
            return eff;
        }

        if (eff > minEffort[r][c])
        {
            continue;
        }

        for (int i = 0; i < 4; ++i)
        {
            int nr = r + dr[i];
            int nc = c + dc[i];

            if (nr >= 0 && nr < rows && nc >= 0 && nc < cols)
            {
                int edgeWeight = absVal(heights[r][c] - heights[nr][nc]);
                // Modified Dijkstra relaxation: take max along the path instead of sum
                int newEffort = maxVal(eff, edgeWeight);

                if (newEffort < minEffort[nr][nc])
                {
                    minEffort[nr][nc] = newEffort;
                    pq.push(newEffort, nr, nc);
                }
            }
        }
    }

    return minEffort[rows - 1][cols - 1];
}

int main()
{
    vector<vector<int>> ex1 = {
        {4, 7, 1},
        {2, 9, 3},
        {6, 5, 8}
    };
    cout << "Example 1 (Expected: 4): " << minimumEffortPath(ex1) << "\n";

    vector<vector<int>> ex2 = {
        {7}
    };
    cout << "Example 2 (Expected: 0): " << minimumEffortPath(ex2) << "\n";

    return 0;
}