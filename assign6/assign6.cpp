#include <iostream>
#include <vector>
#include <algorithm>
using namespace std;

const int INF = 1e9;

vector<vector<int>> g;  // 邻接矩阵
vector<bool> vis;       // 访问标记
int M;                  // 汇点

// DFS 寻找增广路径，返回可推送的最大流量
int dfs(int u, int flow) {
    if (u == M) return flow;  // 到达汇点，返回当前路径的最小流量
    vis[u] = true;
    
    // 遍历所有可能的节点
    for (int v = 1; v <= M; ++v) {
        if (!vis[v] && g[u][v] > 0) {
            int min_flow = min(flow, g[u][v]);
            int pushed = dfs(v, min_flow);
            if (pushed > 0) {
                g[u][v] -= pushed;  // 正向边容量减少
                g[v][u] += pushed;  // 反向边容量增加
                return pushed;
            }
        }
    }
    return 0;
}

// Ford-Fulkerson 主算法
int ford_fulkerson(int s) {
    int max_flow = 0;
    while (true) {
        fill(vis.begin(), vis.end(), false);
        int pushed = dfs(s, INF);
        if (pushed == 0) break;  // 找不到新的增广路径，结束
        max_flow += pushed;
    }
    return max_flow;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    
    int N;
    cin >> N >> M;
    
    // 动态初始化邻接矩阵：(M+1) x (M+1)，所有元素初始为0
    g.resize(M + 1, vector<int>(M + 1, 0));
    vis.resize(M + 1);
    
    // 读入边，填充邻接矩阵
    for (int i = 0; i < N; ++i) {
        int u, v, c;
        cin >> u >> v >> c;
        g[u][v] += c;  // 用 += 处理重边（多条u→v的边容量累加）
    }
    
    cout << ford_fulkerson(1) << endl;
    return 0;
}