#include <iostream>
#include <queue>
#include <vector>

using namespace std;

struct Node {
    int cost;
    int robot;
    int step;

    bool operator>(const Node& other) const {
        return cost > other.cost;
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, k, m;
    cin >> n >> k >> m;

    vector<vector<int>> delta(n, vector<int>(k + 1, 0));
    for (int i = 0; i < n; ++i) {
        int previous = 0;
        for (int j = 1; j <= k; ++j) {
            int current;
            cin >> current;
            delta[i][j] = current - previous;
            previous = current;
        }
    }

    priority_queue<Node, vector<Node>, greater<Node>> heap;
    for (int i = 0; i < n; ++i) {
        heap.push({delta[i][1], i, 1});
    }

    long long answer = 0;
    for (int climbed = 0; climbed < m; ++climbed) {
        Node current = heap.top();
        heap.pop();

        answer += current.cost;

        if (current.step < k) {
            heap.push({delta[current.robot][current.step + 1], current.robot, current.step + 1});
        }
    }

    cout << answer << '\n';
    return 0;
}
