#include <iostream>
#include <vector>
#include <algorithm>
#include <iomanip>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    cout << fixed << setprecision(2);

    int n, C;
    cin >> n >> C;

    vector<pair<double, double>> points(n);
    for (int i = 0; i < n; ++i) {
        cin >> points[i].first >> points[i].second;
    }

    sort(points.begin(), points.end());

    vector<double> sum_x(n + 1, 0.0), sum_y(n + 1, 0.0);
    vector<double> sum_xx(n + 1, 0.0), sum_yy(n + 1, 0.0), sum_xy(n + 1, 0.0);
    for (int i = 1; i <= n; ++i) {
        double x = points[i - 1].first;
        double y = points[i - 1].second;
        sum_x[i] = sum_x[i - 1] + x;
        sum_y[i] = sum_y[i - 1] + y;
        sum_xx[i] = sum_xx[i - 1] + x * x;
        sum_yy[i] = sum_yy[i - 1] + y * y;
        sum_xy[i] = sum_xy[i - 1] + x * y;
    }

    vector<vector<double>> cost(n + 1, vector<double>(n + 1, 0.0));
    for (int l = 1; l <= n; ++l) {
        for (int r = l; r <= n; ++r) {
            int m = r - l + 1;
            if (m == 1) {
                cost[l][r] = 0.0;
                continue;
            }

            double Sx = sum_x[r] - sum_x[l - 1];
            double Sy = sum_y[r] - sum_y[l - 1];
            double Sxx = sum_xx[r] - sum_xx[l - 1];
            double Syy = sum_yy[r] - sum_yy[l - 1];
            double Sxy = sum_xy[r] - sum_xy[l - 1];

            double numerator = m * Sxy - Sx * Sy;
            double denominator = m * Sxx - Sx * Sx;

            double E = Syy - (Sy * Sy) / m - (numerator * numerator) / (m * denominator);
            cost[l][r] = E;
        }
    }

    const double INF = 1e18;
    vector<double> dp(n + 1, INF);
    dp[0] = 0.0;

    for (int i = 1; i <= n; ++i) {
        for (int j = 0; j < i; ++j) {
            if (dp[j] != INF) {
                double current_cost = dp[j] + cost[j + 1][i] + C;
                if (current_cost < dp[i]) {
                    dp[i] = current_cost;
                }
            }
        }
    }

    cout << dp[n] << endl;

    return 0;
}