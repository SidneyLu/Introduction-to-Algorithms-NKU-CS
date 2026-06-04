#include <iostream>
#include <vector>
#include <queue>
#include <algorithm>
using namespace std;

const int INF = 1e9;

vector<vector<int>> g;
vector<int> level, ptr;
int M; 

void add_edge(int from, int to, int cap) {
    g[from][to] += cap;
}

bool bfs(int s, int t) {
    fill(level.begin(), level.end(), -1);
    queue<int> q;
    level[s] = 0;
    q.push(s);

    while (!q.empty()) {
        int u = q.front();
        q.pop();

        for (int v = 1; v <= M; ++v) {
            if (g[u][v] > 0 && level[v] == -1) {
                level[v] = level[u] + 1;
                q.push(v);
                if (v == t) return true;  
            }
        }
    }
    return false;
}

int dfs(int u, int t, int flow) {
    if (u == t || flow == 0) return flow;

    for (int& i = ptr[u]; i <= M; ++i) {
        if (g[u][i] > 0 && level[i] == level[u] + 1) {
            int pushed = dfs(i, t, min(flow, g[u][i]));
            if (pushed > 0) {
                g[u][i] -= pushed;
                g[i][u] += pushed;
                return pushed;
            }
        }
    }
    return 0;
}

// Dinic算法
int max_flow(int s, int t) {
    int total = 0;
    while (bfs(s, t)) {
        fill(ptr.begin(), ptr.end(), 1);
        while (int pushed = dfs(s, t, INF)) {
            total += pushed;
        }
    }
    return total;
}


int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int N;
    cin >> N >> M;

    g.resize(M + 1, vector<int>(M + 1, 0));
    level.resize(M + 1);
    ptr.resize(M + 1);

    for (int i = 0; i < N; ++i) {
        int u, v, c;
        cin >> u >> v >> c;
        add_edge(u, v, c);
    }

    cout << max_flow(1, M) << endl;

    return 0;
}