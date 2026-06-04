#include <iostream>
#include <vector>
#include <queue>
#include <algorithm>
using namespace std;

const long long INF = 1e18;

struct Edge {
    // to:终点
    // cap:容量（long long类型，支持单条边最大1e9容量）
    // rev:反向边在终点邻接表中的索引，实现反向边的O(1)获取
    int to, rev;
    long long cap;
    Edge(int t, int r, long long c) : to(t), rev(r), cap(c) {}
};

vector<vector<Edge>> g;
vector<int> level;
vector<int> ptr;

inline void add_edge(int from, int to, long long cap) {
    // 正向边：rev是反向边即将插入g[to]的位置
    g[from].emplace_back(to, static_cast<int>(g[to].size()), cap);
    // 反向边：rev是正向边刚插入g[from]的位置（size-1），初始容量为0
    g[to].emplace_back(from, static_cast<int>(g[from].size() - 1), 0LL);
}

bool bfs(int s, int t) {
    fill(level.begin(), level.end(), -1);
    queue<int> q;
    level[s] = 0;
    q.push(s);
    
    while (!q.empty()) {
        int u = q.front();
        q.pop();
        for (const Edge& e : g[u]) {
            if (e.cap > 0 && level[e.to] == -1) {
                level[e.to] = level[u] + 1;
                q.push(e.to);
            }
        }
    }
    // 遍历完所有节点后再判断汇点是否可达，确保层次标记完整
    return level[t] != -1;
}

long long dfs(int u, int t, long long flow) {
    if (u == t || flow == 0) return flow;
    // 用引用绑定当前弧指针，修改i即修改ptr[u]，自动跳过已检查过的边
    for (int& i = ptr[u]; i < g[u].size(); ++i) {
        Edge& e = g[u][i];
        if (e.cap > 0 && level[e.to] == level[u] + 1) {
            long long pushed = dfs(e.to, t, min(flow, e.cap));
            if (pushed > 0) {
                e.cap -= pushed;
                g[e.to][e.rev].cap += pushed;
                return pushed;
            }
        }
    }
    return 0;
}

long long max_flow(int s, int t) {
    long long total = 0;
    while (bfs(s, t)) {
        fill(ptr.begin(), ptr.end(), 0);
        while (long long pushed = dfs(s, t, INF)) {
            total += pushed;
        }
    }
    return total;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    
    int N, M;
    cin >> N >> M;
    
    g.resize(M + 1);
    level.resize(M + 1);
    ptr.resize(M + 1);
    
    for (int i = 0; i < N; ++i) {
        int u, v;
        long long c;
        cin >> u >> v >> c;
        if (c > 0) {
            add_edge(u, v, c);
        }
    }
    
    cout << max_flow(1, M) << '\n';
    
    return 0;
}