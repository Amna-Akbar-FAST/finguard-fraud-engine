#include <iostream>
#include <vector>
#include <queue>
#include <algorithm>
using namespace std;
vector<int> extractOddCycle(int u, int v, const vector<int>& parent)
{
    vector<int> pathU, pathV;
    int curr = u;
    while (curr != -1)
    {
        pathU.push_back(curr);
        curr = parent[curr];
    }
    curr = v;
    while (curr != -1)
    {
        pathV.push_back(curr);
        curr = parent[curr];
    }

    int i = (int)pathU.size() - 1;
    int j = (int)pathV.size() - 1;
    while (i >= 0 && j >= 0 && pathU[i] == pathV[j])
    {
        i--;
        j--;
    }
    int lca = pathU[i + 1];

    vector<int> cycle;
    for (int k = 0; k <= i; ++k)
    {
        cycle.push_back(pathU[k]);
    }
    cycle.push_back(lca);
    for (int k = j; k >= 0; --k)
    {
        cycle.push_back(pathV[k]);
    }
    return cycle;
}

void printCycle(const string& method, const vector<int>& cycle)
{
    cout << "  [" << method << "] Odd Cycle Found: ";
    for (size_t i = 0; i < cycle.size(); ++i)
    {
        cout << cycle[i] << (i + 1 < cycle.size() ? " -> " : "");
    }
    cout << " -> " << cycle[0] << "\n";
}

bool isBipartiteBFS(vector<vector<int>>& graph)
{
    int n = graph.size();
    vector<int> color(n, -1);
    vector<int> parent(n, -1);

    for (int start = 0; start < n; ++start)
    {
        if (color[start] != -1)
        {
            continue;
        }

        queue<int> q;
        color[start] = 0;
        q.push(start);

        while (!q.empty())
        {
            int u = q.front();
            q.pop();

            for (int v : graph[u])
            {
                if (color[v] == -1)
                {
                    color[v] = 1 - color[u];
                    parent[v] = u;
                    q.push(v);
                }
                else if (color[v] == color[u])
                {
                    printCycle("BFS", extractOddCycle(u, v, parent));
                    return false;
                }
            }
        }
    }
    return true;
}

bool dfsBipartiteHelper(int u, int c, const vector<vector<int>>& graph,
    vector<int>& color, vector<int>& parent, vector<int>& cycle)
{
    color[u] = c;
    for (int v : graph[u])
    {
        if (color[v] == -1)
        {
            parent[v] = u;
            if (!dfsBipartiteHelper(v, 1 - c, graph, color, parent, cycle))
            {
                return false;
            }
        }
        else if (color[v] == color[u])
        {
            cycle = extractOddCycle(u, v, parent);
            return false;
        }
    }
    return true;
}

bool isBipartiteDFS(vector<vector<int>>& graph)
{
    int n = graph.size();
    vector<int> color(n, -1);
    vector<int> parent(n, -1);
    vector<int> cycle;

    for (int start = 0; start < n; ++start)
    {
        if (color[start] == -1)
        {
            if (!dfsBipartiteHelper(start, 0, graph, color, parent, cycle))
            {
                printCycle("DFS", cycle);
                return false;
            }
        }
    }
    return true;
}

int main()
{
    vector<vector<int>> g1 = { {1, 2, 3}, {0, 2}, {0, 1, 3}, {0, 2} };
    cout << "Example 1 (Expected: false):\n";
    cout << "  BFS: " << boolalpha << isBipartiteBFS(g1) << "\n";
    cout << "  DFS: " << boolalpha << isBipartiteDFS(g1) << "\n\n";

    vector<vector<int>> g2 = { {1, 3}, {0, 2}, {1, 3}, {0, 2} };
    cout << "Example 2 (Expected: true):\n";
    cout << "  BFS: " << boolalpha << isBipartiteBFS(g2) << "\n";
    cout << "  DFS: " << boolalpha << isBipartiteDFS(g2) << "\n";

    return 0;
}