#include <iostream>
#include <vector>

using namespace std;

int minVal(int a, int b)
{
    return (a < b) ? a : b;
}

struct IterativeTarjanResult
{
    vector<vector<int>> bridges;
    vector<int> articulationPoints;
};

IterativeTarjanResult runIterativeTarjan(int n, const vector<vector<int>>& connections)
{
    vector<vector<int>> adj(n);
    for (const auto& edge : connections)
    {
        adj[edge[0]].push_back(edge[1]);
        adj[edge[1]].push_back(edge[0]);
    }

    vector<int> disc(n, -1), low(n, -1), parent(n, -1);
    vector<int> edgeIdx(n, 0);
    vector<int> childCount(n, 0);
    vector<bool> isAP(n, false);
    vector<vector<int>> bridges;
    int timer = 0;

    for (int start = 0; start < n; ++start)
    {
        if (disc[start] != -1)
        {
            continue;
        }

        // Use std::vector as an explicit LIFO stack (avoids <stack>)
        vector<int> st;
        st.push_back(start);
        disc[start] = low[start] = timer++;

        while (!st.empty())
        {
            int u = st.back();

            if (edgeIdx[u] < (int)adj[u].size())
            {
                int v = adj[u][edgeIdx[u]++];
                if (v == parent[u])
                {
                    continue;
                }

                if (disc[v] == -1)
                {
                    parent[v] = u;
                    childCount[u]++;
                    disc[v] = low[v] = timer++;
                    st.push_back(v);
                }
                else
                {
                    low[u] = minVal(low[u], disc[v]);
                }
            }
            else
            {
                st.pop_back();
                int p = parent[u];
                if (p != -1)
                {
                    low[p] = minVal(low[p], low[u]);

                    if (low[u] > disc[p])
                    {
                        bridges.push_back({ p, u });
                    }
                    if (parent[p] != -1 && low[u] >= disc[p])
                    {
                        isAP[p] = true;
                    }
                }
                else
                {
                    if (childCount[u] > 1)
                    {
                        isAP[u] = true;
                    }
                }
            }
        }
    }

    vector<int> aps;
    for (int i = 0; i < n; ++i)
    {
        if (isAP[i])
        {
            aps.push_back(i);
        }
    }

    return { bridges, aps };
}

vector<vector<int>> criticalConnections(int n, vector<vector<int>>& connections)
{
    return runIterativeTarjan(n, connections).bridges;
}

int main()
{
    vector<vector<int>> conn1 = { {0,1},{1,2},{2,0},{1,3},{3,4},{4,5},{5,3} };
    auto bridges1 = criticalConnections(6, conn1);
    cout << "Example 1 Critical Connections: ";
    for (auto& b : bridges1)
    {
        cout << "[" << b[0] << "," << b[1] << "] ";
    }
    cout << "\n";

    vector<vector<int>> g1_edges = {
        {0,1}, {0,2}, {0,3}, {1,4}, {1,5}, {2,3},
        {2,5}, {3,6}, {4,7}, {5,6}, {5,7}, {6,7}
    };
    auto resG1 = runIterativeTarjan(8, g1_edges);
    cout << "G1 Critical Connections (Bridges): ";
    if (resG1.bridges.empty())
    {
        cout << "None";
    }
    for (auto& b : resG1.bridges)
    {
        cout << "[" << b[0] << "," << b[1] << "] ";
    }
    cout << "\n";

    cout << "G1 Articulation Points: ";
    if (resG1.articulationPoints.empty())
    {
        cout << "None";
    }
    for (int ap : resG1.articulationPoints)
    {
        cout << ap << " ";
    }
    cout << "\n";

    return 0;
}