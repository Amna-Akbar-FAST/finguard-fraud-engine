#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <random>
using namespace std;
struct IntQueue 
{
    vector<int> buf;
    int head = 0;

    void push(int x) 
    {
        buf.push_back(x); 
    }
    int pop()
    {
        return buf[head++];
    }
    bool empty() const 
    {
        return head >= (int)buf.size(); 
    }
};

struct Graph 
{
    int V;
    bool directed;
    vector<vector<int>> mat; // adjacency matrix
    vector<vector<int>> adj; // adjacency list

    Graph(int vertices = 0, bool is_dir = false) : V(vertices), directed(is_dir) 
    {
        mat.assign(V, vector<int>(V, 0));
        adj.assign(V, vector<int>());
    }

    // Fill BOTH representations from the file
    void load(string file) 
    {
        ifstream infile(file);
        if (!infile) 
        {
            cerr << "Error: Could not open " << file << "\n";
            return;
        }
        int E, dir_flag, weighted_flag;
        infile >> V >> E >> dir_flag >> weighted_flag;
        directed = (dir_flag == 1);

        mat.assign(V, vector<int>(V, 0));
        adj.assign(V, vector<int>());

        for (int i = 0; i < E; ++i)
        {
            int u, v, w = 1;
            infile >> u >> v;
            if (weighted_flag) infile >> w;

            mat[u][v] = 1;
            adj[u].push_back(v);
            if (!directed) 
            {
                mat[v][u] = 1;
                adj[v].push_back(u);
            }
        }

        // Insertion sort each adjacency list in ascending order (avoids <algorithm>)
        for (int u = 0; u < V; ++u)
        {
            for (int i = 1; i < (int)adj[u].size(); ++i) 
            {
                int key = adj[u][i];
                int j = i - 1;
                while (j >= 0 && adj[u][j] > key)
                {
                    adj[u][j + 1] = adj[u][j];
                    --j;
                }
                adj[u][j + 1] = key;
            }
        }
        infile.close();
    }

    // Rebuild adj from mat
    void matrixToList()
    {
        adj.assign(V, vector<int>());
        for (int u = 0; u < V; ++u) 
        {
            for (int v = 0; v < V; ++v) 
            {
                if (mat[u][v] != 0) 
                {
                    adj[u].push_back(v);
                }
            }
        }
    }

    // Rebuild mat from adj
    void listToMatrix()
    {
        mat.assign(V, vector<int>(V, 0));
        for (int u = 0; u < V; ++u) 
        {
            for (int v : adj[u])
            {
                mat[u][v] = 1;
            }
        }
    }

    // Reverse every edge in BOTH representations
    Graph transpose() 
    {
        Graph gT(V, directed);
        // 1. Transpose Matrix: O(V^2)
        for (int u = 0; u < V; ++u)
        {
            for (int v = 0; v < V; ++v) 
            {
                gT.mat[v][u] = mat[u][v];
            }
        }
        // 2. Transpose Adjacency List: O(V + E)
        for (int u = 0; u < V; ++u) 
        {
            for (int v : adj[u])
            {
                gT.adj[v].push_back(u);
            }
        }
        return gT;
    }

    // BFS Tree from src
    void bfsTree(int src, vector<int>& parent, vector<int>& dist) 
    {
        parent.assign(V, -1);
        dist.assign(V, -1);
        IntQueue q;

        dist[src] = 0;
        q.push(src);

        while (!q.empty()) 
        {
            int u = q.pop();
            for (int v : adj[u])
            {
                if (dist[v] == -1) 
                {
                    dist[v] = dist[u] + 1;
                    parent[v] = u;
                    q.push(v);
                }
            }
        }
    }

    // Recursive helper for DFS
    void dfsVisit(int u, vector<int>& visited, vector<int>& parent,
        vector<int>& disc, vector<int>& fin, int& time)
    {
        visited[u] = 1;
        disc[u] = ++time;
        for (int v : adj[u]) 
        {
            if (!visited[v]) 
            {
                parent[v] = u;
                dfsVisit(v, visited, parent, disc, fin, time);
            }
        }
        fin[u] = ++time;
    }

    // DFS Tree from src
    void dfsTree(int src, vector<int>& parent, vector<int>& disc, vector<int>& fin) 
    {
        parent.assign(V, -1);
        disc.assign(V, -1);
        fin.assign(V, -1);
        vector<int> visited(V, 0);
        int time = 0;

        dfsVisit(src, visited, parent, disc, fin, time);
    }

    void printMatrix() const 
    {
        cout << "Adjacency Matrix:\n";
        for (int u = 0; u < V; ++u)
        {
            for (int v = 0; v < V; ++v) 
            {
                cout << mat[u][v] << " ";
            }
            cout << "\n";
        }
    }

    void printList() const 
    {
        cout << "Adjacency List:\n";
        for (int u = 0; u < V; ++u) 
        {
            cout << u << ": ";
            for (int v : adj[u]) cout << v << " ";
            cout << "\n";
        }
    }
};

void printIndentedTree(int u, const vector<vector<int>>& children, int depth = 0) 
{
    for (int i = 0; i < depth; ++i) cout << "  ";
    cout << u << "\n";
    for (int child : children[u])
    {
        printIndentedTree(child, children, depth + 1);
    }
}

void displayTree(const string& title, int src, const vector<int>& parent)
{
    cout << title << " Parent Array: [ ";
    for (int p : parent) cout << p << " ";
    cout << "]\n";

    int V = parent.size();
    vector<vector<int>> children(V);
    for (int v = 0; v < V; ++v) 
    {
        if (parent[v] != -1)
        {
            children[parent[v]].push_back(v);
        }
    }
    cout << title << " Indented Tree:\n";
    printIndentedTree(src, children);
}

// Part (a): Verify matrixToList -> listToMatrix on 100 random graphs
void testRandomRoundTrips() 
{
    mt19937 rng(42);
    int passed = 0;
    for (int t = 0; t < 100; ++t) 
    {
        int V = (rng() % 15) + 5;
        bool dir = (rng() % 2 == 1);
        Graph g(V, dir);

        for (int u = 0; u < V; ++u) 
        {
            for (int v = (dir ? 0 : u + 1); v < V; ++v) 
            {
                if (u != v && (rng() % 3 == 0)) 
                {
                    g.mat[u][v] = 1;
                    if (!dir) g.mat[v][u] = 1;
                }
            }
        }
        vector<vector<int>> original_mat = g.mat;
        g.matrixToList();
        g.mat.clear();
        g.listToMatrix();
        if (g.mat == original_mat) 
        {
            passed++;
        }
        else 
        {
            cerr << "Mismatch on test " << t << "\n";
            return;
        }
    }
    cout << "SUCCESS: " << passed << "/100 random graph round-trips matched!\n";
}

int main(int argc, char* argv[]) 
{
    string file1 = (argc > 1) ? argv[1] : "g1.txt";

    // --- PART (a) ---
    cout << " PART (a)\n";
    Graph g1;
    g1.load(file1);
    g1.printMatrix();
    g1.printList();

    cout << "Vertex Degrees (G1):\n";
    for (int u = 0; u < g1.V; ++u) 
    {
        cout << "Vertex " << u << ": degree = " << g1.adj[u].size() << "\n";
    }
    testRandomRoundTrips();

    // --- PART (b) ---
    cout << "\n PART (b) \n";
    vector<int> bfs_parent, bfs_dist;
    g1.bfsTree(0, bfs_parent, bfs_dist);
    displayTree("BFS", 0, bfs_parent);

    vector<int> dfs_parent, dfs_disc, dfs_fin;
    g1.dfsTree(0, dfs_parent, dfs_disc, dfs_fin);
    displayTree("DFS", 0, dfs_parent);

    // --- PART (c) ---
    if (argc > 2)
    {
        cout << "\n PART (c) \n";
        Graph g2;
        g2.load(argv[2]);
        vector<int> in_deg(g2.V, 0), out_deg(g2.V, 0);
        for (int u = 0; u < g2.V; ++u)
        {
            out_deg[u] = g2.adj[u].size();
            for (int v : g2.adj[u])
            {
                in_deg[v]++;
            }
        }
        cout << "Vertex In-Degrees & Out-Degrees (G2):\n";
        for (int u = 0; u < g2.V; ++u)
        {
            cout << "Vertex " << u << ": in-degree = " << in_deg[u]
                << ", out-degree = " << out_deg[u] << "\n";
        }
        Graph g2T = g2.transpose();
        cout << "\nTransposed G2:\n";
        g2T.printMatrix();
        g2T.printList();
    }
}