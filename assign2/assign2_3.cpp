#include <iostream>
#include <vector>
#include <deque>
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

    deque<pair<int, int>> points;
    points.push_back({0, 0});
    distance[0][0] = grid[0][0];
    visiting[0][0] = true;

    int dx[] = {1, -1, 0, 0};
    int dy[] = {0, 0, 1, -1};

    while (!points.empty()) 
    {
        int x = points.front().first;
        int y = points.front().second;
        points.pop_front();
        visiting[x][y] = false;

        for (int k = 0; k < 4; ++k) 
        {
            int x_prime = x + dx[k];
            int y_prime = y + dy[k];

            if (x_prime < 0 || x_prime >= m || y_prime < 0 || y_prime >= n)
                continue;

            int w = grid[x_prime][y_prime];


            if (distance[x][y] != INT_MAX && distance[x][y] + w < distance[x_prime][y_prime]) 
            {
                distance[x_prime][y_prime] = distance[x][y] + w;

                if (!visiting[x_prime][y_prime]) 
                {
                    if (w == 0) 
                        points.push_front({x_prime, y_prime});
                    else 
                        points.push_back({x_prime, y_prime});
                    
                    visiting[x_prime][y_prime] = true;
                }
            }
        }
    }

    cout << distance[m-1][n-1] << endl;
    return 0;
}