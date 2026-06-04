#include <iostream>
#include <vector>
#include <algorithm> 
using namespace std;

class FenwickTree {
private:
    int n;
    vector<long long> tree;

public:
    FenwickTree(int size) : n(size), tree(size + 1, 0) {}

    void update(int idx, long long val) {
        while (idx <= n) {
            tree[idx] += val;
            idx += idx & -idx;
        }
    }

    long long query(int idx) {
        long long res = 0;
        while (idx > 0) {
            res += tree[idx];
            idx -= idx & -idx; 
        }
        return res;
    }
};

long long smallSum(vector<long long>& arr) {
    if (arr.empty() || arr.size() == 1) return 0;

    vector<long long> sorted_arr = arr;
    sort(sorted_arr.begin(), sorted_arr.end());

    FenwickTree ft(sorted_arr.size());
    long long total = 0;

    for (long long num : arr) {

        int rank = lower_bound(sorted_arr.begin(), sorted_arr.end(), num) - sorted_arr.begin() + 1;
        
        total += ft.query(rank);
        
        ft.update(rank, num);
    }

    return total;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    cin >> n;
    vector<long long> arr(n);
    for (int i = 0; i < n; ++i) {
        cin >> arr[i];
    }

    cout << smallSum(arr) << endl;
    return 0;
}