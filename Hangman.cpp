#include<iostream>
#include<cstdlib>
using namespace std;
void boarders(char name[50],bool shown[50]){
	for( int i=0; i<50;i++){
		if(name[i]==0){
	
			break;
		}
		if(shown[i]== true){
			cout<<name[i];
	    }
	else{
	cout<<"_ ";
	    }
		
	}
}

void drawnman(int wrong){

	if(wrong>=1) cout<<" ______";
	cout<<endl;


	if(wrong>=2) cout<<"     |";
	cout<<endl;


	if(wrong>=3) cout<<"     O";
	cout<<endl;


	cout<<"    ";
	if(wrong>=4) cout<<"/"; else cout<<" ";
	if(wrong>=5) cout<<"|"; else cout<<" ";
	if(wrong>=6) cout<<"\\"; else cout<<" ";
	cout<<endl;

	cout<<"    ";
	if(wrong>=7) cout<<"/"; else cout<<" ";
	cout<<" ";
	if(wrong>=8) cout<<"\\"; else cout<<" ";
	cout<<endl;
	} 
	bool hasWon(char name[50], bool shown[50]){
	for(int i=0; i<50; i++){
		if(name[i]==0){
			break;
		}
		if(shown[i]==false){
			return false;
		}
	}
	return true;
}

int main(){
	cout<<"WELCOME TO THE HANGMAN"<<endl;

	bool shown[50]={false};
	int wrong=0;
char guess;
char name[50];
cout<<"Enter the word  and ️Make sure the player don't see your word:"<<endl;
cin.getline(name,50);
for(int i=0; i<50; i++){
	if(name[i]==' '){
		shown[i]=true;
	}
}
system("cls");
boarders(name,shown);
cout<<endl;


char tries[26];
for(int i=0; i<26;i++){
	bool repeat;
	
	do{
		repeat=false;

cout<<endl;
cout<<endl;
		cout<<"Guess the letter which is in the word:"<<endl;
cin>>guess;	

     for(int j=0;j<i;j++){
     	if(guess==tries[j]){
     		repeat=true;
		 }
	 }

	 
	
	}while(repeat);


tries[i]=guess;
bool found= false;
cout<<guess;

for(int i=0;i<50;i++){
	if (name[i]==0){
		break;
	}
if(guess==name[i]){
	shown[i]=true;
	found=true; 
	
}}
if(found == false){
		wrong = wrong + 1;
}

system("cls");

boarders(name,shown);
cout<<endl;
drawnman(wrong);

cout<<"Used letters: ";
for(int k=0; k<=i; k++){
	cout<<tries[k]<<" ";

	}
	
if(wrong==8){
cout<<"\n The Man is hanged "<<endl; 
 cout<<"The real  word was:  "<<name;
 break;}
 
if(hasWon(name, shown)){
	cout<<endl;
	cout<<"You win!"<<endl;
	break;
}
}

return 0;
}
