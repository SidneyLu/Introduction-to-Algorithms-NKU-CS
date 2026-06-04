#include <iostream>
#include <vector>

using namespace std;

int main()
{
    int n;
    int matched = 0;
    cin >> n;

    vector<vector<int>> manPreference(n, vector<int>(n));
    vector<vector<int>> womanPreference(n, vector<int>(n));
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
        for(int j = 0; j < n; j++){
            cin >> womanPreference[i][j];
        }
    }

    bool dating = true;

    while(dating){
        for(int i = 0; i < n; i++){
            if(!manDating[i]) {
                for(int candidate : manPreference[i]){
                    if(!womanDating[candidate]){
                        match[i] = candidate;
                        boyfriend[candidate] = i;
                        manDating[i] = true;
                        womanDating[candidate] = true;
                        break;
                    }
                    else{

                        int current_man = boyfriend[candidate];
                        int new_rank = -1, current_rank = -1;
                        
                        for(int j = 0; j < n; j++){
                            if(womanPreference[candidate-1][j] == i+1){
                                new_rank = j;
                                break;
                            }
                        }
                        
                        for(int j = 0; j < n; j++){
                            if(womanPreference[candidate-1][j] == current_man+1){
                                current_rank = j;
                                break;
                            }
                        }
                        
                    
                        if(new_rank < current_rank){
                            match[current_man] = 0;
                            manDating[current_man] = false;
                            match[i] = candidate;
                            boyfriend[candidate] = i;
                            manDating[i] = true;
                            womanDating[candidate] = true;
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
        if(i == n-1){
            cout<<match[i];
        }
        else{
            cout<<match[i]<<" ";
        }
    }

    return 0;
}