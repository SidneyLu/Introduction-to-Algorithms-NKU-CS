#include <iostream>
#include <vector>
using namespace std;

long long merge(vector<long long>& arr, vector<long long>& temp, int l, int mid, int r) {
    int i = l;       
    int j = mid + 1; 
    int k = l;       
    long long res = 0; 

    while (i <= mid && j <= r) {
        if (arr[i] <= arr[j]) {
            res += arr[i] * (r - j + 1);
            temp[k++] = arr[i++];
        } else {
            temp[k++] = arr[j++];
        }
    }

    while (i <= mid) temp[k++] = arr[i++];
    while (j <= r) temp[k++] = arr[j++];

    for (int p = l; p <= r; p++) {
        arr[p] = temp[p];
    }

    return res;
}


long long mergeSort(vector<long long>& arr, vector<long long>& temp, int l, int r) {
    if (l >= r) return 0;
    int mid = l + (r - l) / 2;
    long long left_sum = mergeSort(arr, temp, l, mid);
    long long right_sum = mergeSort(arr, temp, mid + 1, r);
    long long merge_sum = merge(arr, temp, l, mid, r);
    return left_sum + right_sum + merge_sum;
}


long long smallSum(vector<long long>& arr) {
    if (arr.empty() || arr.size() == 1) return 0;
    vector<long long> temp(arr.size());
    return mergeSort(arr, temp, 0, arr.size() - 1);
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