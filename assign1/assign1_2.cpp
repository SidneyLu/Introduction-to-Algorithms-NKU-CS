#include <iostream>
#include <vector>

using namespace std;

int main()
{
    int n;
    cin >> n;

    vector<vector<int>> manPreference(n, vector<int>(n));
    vector<vector<int>> womanRank(n, vector<int>(n + 1));
    vector<int> match(n, 0);
    vector<int> boyfriend(n, 0);
    vector<bool> manDating(n, false);
    vector<bool> womanDating(n, false);

    for(int i = 0; i < n; i++){
        for(int j = 0; j < n; j++){
            cin >> manPreference[i][j];
        }
    }

    for(int i = 0; i < n; i++){
        int manId;
        for(int j = 0; j < n; j++){
            cin >> manId;
            womanRank[i][manId] = j;
        }
    }

    bool dating = true;
    while(dating){
        for(int i = 0; i < n; i++){
            if(!manDating[i]) {
                for(int candidate : manPreference[i]){
                    int candidateIdx = candidate - 1;
                    if(!womanDating[candidateIdx]){
                        match[i] = candidate;
                        boyfriend[candidateIdx] = i;
                        manDating[i] = true;
                        womanDating[candidateIdx] = true;
                        break;
                    }
                    else{
                        int current_man = boyfriend[candidateIdx];
                        int new_rank = womanRank[candidateIdx][i + 1];
                        int current_rank = womanRank[candidateIdx][current_man + 1];
                        
                        if(new_rank < current_rank){
                            match[current_man] = 0;
                            manDating[current_man] = false;
                            match[i] = candidate;
                            boyfriend[candidateIdx] = i;
                            manDating[i] = true;
                            break;
                        }
                    }
                }
            }
        }

        int datingcount = 0;
        for(int i = 0; i < n; i++){
            if(manDating[i]){
                datingcount++;
            }
        }
        if(datingcount == n){
            dating = false;
        }
    }

    for(int i = 0; i < n; i++){
        if(i == n - 1){
            cout << match[i];
        }
        else{
            cout << match[i] << " ";
        }
    }

    return 0;
}