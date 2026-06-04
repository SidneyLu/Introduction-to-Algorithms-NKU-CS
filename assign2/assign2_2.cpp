#include <iostream>
#include <vector>
#include <queue>
#include <climits>
using namespace std;

int main() 
{

    int m, n;
    cin >> m >> n;

    vector<vector<int>> grid(m, vector<int>(n));
    for(int i = 0; i < m; i++){
        for(int j = 0; j < n; j++){
            cin >> grid[i][j];
        }
    }

 
    vector<vector<int>> distance(m, vector<int>(n, INT_MAX));

    vector<vector<bool>> visiting(m, vector<bool>(n, false));

    priority_queue<pair<int, pair<int, int>>, vector<pair<int, pair<int, int>>>, greater<pair<int, pair<int, int>>>> points;
    
    points.push({grid[0][0], {0, 0}});
    distance[0][0] = grid[0][0];
    visiting[0][0] = true;

    int dx[] = {1, -1, 0, 0};
    int dy[] = {0, 0, 1, -1};

    while (!points.empty()) 
    {

        auto top = points.top();
        points.pop();
        int cost = top.first;
        int x = top.second.first;
        int y = top.second.second;

 
        visiting[x][y] = false;

        if (cost > distance[x][y]) continue;

        for (int k = 0; k < 4; ++k) 
        {
            int x_prime = x + dx[k];
            int y_prime = y + dy[k];
            int w = grid[x_prime][y_prime];

            if (x_prime < 0 || x_prime >= m || y_prime < 0 || y_prime >= n)
                continue;

            if (distance[x][y] != INT_MAX && distance[x][y] + w < distance[x_prime][y_prime]) 
            {
                distance[x_prime][y_prime] = distance[x][y] + w;

         
                if (!visiting[x_prime][y_prime]) 
                {
                    points.push({distance[x_prime][y_prime], {x_prime, y_prime}});
                    visiting[x_prime][y_prime] = true;
                }
            }
        }
    }

    cout << distance[m-1][n-1] << endl;
    return 0;
}