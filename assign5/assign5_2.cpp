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

    const double INF = 1e18;
    vector<double> dp(n + 1, INF);
    dp[0] = 0.0;

    for (int i = 1; i <= n; ++i) {
        double Sx = 0.0;
        double Sy = 0.0;
        double Sxx = 0.0;
        double Syy = 0.0;
        double Sxy = 0.0;
        for (int j = i; j >= 1; --j) {
            double x = points[j-1].first;
            double y = points[j-1].second;
            Sx += x;
            Sy += y;
            Sxx += x * x;
            Syy += y * y;
            Sxy += x * y;
        
            int m = i - j + 1;
            double numerator = m * Sxy - Sx * Sy;
            double denominator = m * Sxx - Sx * Sx;
            double E = Syy - (Sy * Sy) / m - (numerator * numerator) / (m * denominator);
        
            if (dp[j-1] + E + C < dp[i]) {
                dp[i] = dp[j-1] + E + C;
            }
        }
    }
    
    cout << dp[n] << endl;

    return 0;
}