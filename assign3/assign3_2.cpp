#include <climits>
#include <iostream>
#include <vector>

using namespace std;

int main() {
    
    int n, k, m;
    cin >> n >> k >> m;

    vector<vector<int>> time_cost(n + 1, vector<int>(k + 1, 0));
    for (int i = 1; i <= n; ++i) {
        for (int j = 1; j <= k; ++j) {
            cin >> time_cost[i][j];
        }
    }

    const int INF = INT_MAX / 2;
    vector<int> dp(m + 1, INF);
    vector<int> next_dp(m + 1, INF);
    dp[0] = 0;

    for (int i = 1; i <= n; ++i) {
        for (int total = 0; total <= m; ++total) {
            next_dp[total] = dp[total];
        }

        for (int height = 1; height <= k; ++height) {
            for (int total = height; total <= m; ++total) {
                if (dp[total - height] != INF) {
                    next_dp[total] = min(next_dp[total], dp[total - height] + time_cost[i][height]);
                }
            }
        }

        dp.swap(next_dp);
    }

    cout << dp[m] << '\n';
    return 0;
}
