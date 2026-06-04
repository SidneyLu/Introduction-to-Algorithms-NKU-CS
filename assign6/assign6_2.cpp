#include <iostream>
#include <vector>
#include <cstring>
#include <algorithm>
using namespace std;

const int INF = 1e9;

// 优化边的存储与访问、查找
struct Edge {
    int to, cap, rev;
    Edge(int t, int c, int r) : to(t), cap(c), rev(r) {}
};

vector<vector<Edge>> g;
vector<bool> vis;

void add_edge(int from, int to, int cap) {
    g[from].emplace_back(to, cap, (int)g[to].size());
    g[to].emplace_back(from, 0, (int)g[from].size() - 1);
}

int dfs(int u, int t, int flow) {
    if (u == t) return flow;
    vis[u] = true;
    for (Edge &e : g[u]) {
        if (!vis[e.to] && e.cap > 0) {
            int pushed = dfs(e.to, t, min(flow, e.cap));
            if (pushed > 0) {
                e.cap -= pushed;
                g[e.to][e.rev].cap += pushed;
                return pushed;
            }
        }
    }
    return 0;
}

int ford_fulkerson(int s, int t) {
    int total = 0;
    while (true) {
        fill(vis.begin(), vis.end(), false);
        int f = dfs(s, t, INF);
        if (f == 0) break;
        total += f;
    }
    return total;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int N, M;
    cin >> N >> M;
    g.resize(M + 1);
    vis.resize(M + 1);

    for (int i = 0; i < N; ++i) {
        int u, v, c;
        cin >> u >> v >> c;
        add_edge(u, v, c);
    }

    cout << ford_fulkerson(1, M) << endl;
    return 0;
}