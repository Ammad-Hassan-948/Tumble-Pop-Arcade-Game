#include <iostream>
#include <fstream>
#include <cmath>
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <SFML/Window.hpp>

using namespace sf;
using namespace std;

//in other words, the screen has 1136 cols and 896 rows
int screen_x = 1136;
int screen_y = 896;

void display_level(RenderWindow& window, char**lvl, Texture& bgTex,Sprite& bgSprite,Texture& blockTexture,Sprite& blockSprite, 
    const int height, const int width, const int cell_size, bool useSlopes)
{
	window.draw(bgSprite); // to draw background first

	for (int i = 0; i < height; i += 1)
	{
		for (int j = 0; j < width; j += 1)
		{

			if ((lvl[i][j] == '#')||(lvl[i][j]== '-'))
			{
				//traversing the array, at each #, the block is set; 
				// for level 1, the blocks are hardcoded to where # should be
				blockSprite.setPosition(j * cell_size, i * cell_size);
				window.draw(blockSprite);
			}
		}
	}

}

//for level 2

void display_level_2(RenderWindow& window, char**lvl, Texture& bgTex,Sprite& bgSprite,Texture& blockTexture,Sprite& blockSprite, Sprite& slopeUpSprite, Sprite& slopeDownSprite, const int height, const int width, const int cell_size)
{
	window.draw(bgSprite);

	for (int i = 0; i < height; i += 1)
	{
		for (int j = 0; j < width; j += 1)
		{

			if (lvl[i][j] == '#' || lvl[i][j] == '-')
			{
				blockSprite.setPosition(j * cell_size, i * cell_size);
				window.draw(blockSprite);
			}


            else if (lvl[i][j] == 'U') { // Slope Up 
                slopeUpSprite.setPosition(j * cell_size, i * cell_size);
                window.draw(slopeUpSprite);
            }
            else if (lvl[i][j] == 'D') { // Slope Down
                slopeDownSprite.setPosition(j * cell_size, i * cell_size);
                window.draw(slopeDownSprite);
            }
		}
	}
}

void intToChar(int n, char str[]){

    if (n==0){
        str[0] = '0'; str[1] = '\0';
        return;
    }
//extracting digits in reverse
    int i = 0;
    while(n!=0){
        int digit= n%10;
        str[i] = '0' + digit; //digit into its ascii; storing in i, incrementing i to i++
        i++;
        n = n/10; 
    }
    str[i] = '\0';

    //reversing th string

    int start = 0; int end = i-1;
    while(start<end){
        char temp = str[start];
        str[start] = str[end];
        str[end] = temp;
        start++; end--;
    }
}

void updateScoreText(Text& text, const char* label, int value){
    char buffer[32];
    int label_len = 0;
    while(label[label_len]!= '\0'){
        buffer[label_len] = label[label_len];
        label_len++;
    }

    intToChar(value, &buffer[label_len]);
    text.setString(buffer);
}

void displaytheHUD(RenderWindow& window, int lives, int score, int level, Font &font){
        Text scoreText, levelText, livesText;

    livesText.setFont(font);
    livesText.setCharacterSize(30);
    livesText.setFillColor(Color::White);
    updateScoreText(livesText, "Lives: ", lives);   
    livesText.setPosition(20, 20);

    scoreText.setFont(font);
    scoreText.setCharacterSize(30);
    scoreText.setFillColor(Color::White);
    updateScoreText(scoreText, "Score: ", score);  
    scoreText.setPosition(400, 20);

    levelText.setFont(font);
    levelText.setCharacterSize(30);
    levelText.setFillColor(Color::White);
    updateScoreText(levelText, "Level: ", level);
    levelText.setPosition(900, 20);

    window.draw(livesText);
    window.draw(scoreText);
    window.draw(levelText);

}

//scoring system

void CapturePoints(int& player_score, int enemyType){
    //ghost = 50, skeleton = 75, invisible man = 150m chelnov = 200
    int points[4] = {50, 75, 150, 200};
    if (enemyType>=0 && enemyType<4){
        player_score = player_score + points[enemyType];
    } 
}

void ProjectileDefeatPoints(int& player_score, int enemyType, int& combo, int consecutiveKills){
    int basepoints[4] = {50, 75, 150, 200};
    int points = 0;

    if (enemyType>=0 && enemyType<4){
        points = basepoints[enemyType]*2; //double if defeated enemy by shooting
    } 

    if (consecutiveKills == 2){
        points+=200;
    }
    else if (consecutiveKills >=3) points+=500;

    combo++;
    if (combo >=3 && combo <=4){
        points = (int)(points*1.5f);
    }
    else if (combo>=5 && combo <=7){
        points = (int)(points*2.0f);
    }

    player_score = player_score + points;
}

void LevelClearBonus(int& score, int level, float timetaken, bool noDamage){

    if (level==1){
        score +=1000;
        if (noDamage) score +=1500;

        if (timetaken<30) score +=2000;
        else if (timetaken<45) score +=1000;
        else if (timetaken<60) score +=500;
    }

    else if (level ==2){
        score+=2000;
        if (noDamage) score +=2500;
        if (timetaken<60) score +=3000;
        else if (timetaken<90) score +=1500;
        else if (timetaken<120) score +=750;
    }
}

void DamagePenalty(int& score, int &combo){
    score -=50;
    if (score <0) score = 0;
    combo = 0; //resetting combo on damage
}

void DeathPenalty(int&score, int&combo){
    score -=200; 
    if (score <200) score = 0;
    combo = 0;
}

void player_gravity_vertical_collisions(char** lvl, float& offset_y, float& velocityY, bool& onGround, 
	const float& gravity, float& terminal_Velocity,
	 float& entity_x, float& entity_y,
	const int cell_size, int& Pheight, int& Pwidth, bool dropInput)
{
	offset_y = entity_y + velocityY;

//offset_y is the predicted next position in terms of y of the player

	//lvl [][] had integer indexes array in terms of height and width not pixels; 
	//predictive characters of y's next

	//predicted Cells below the player
	// Bounds checking to prevent segmentation faults
	int bottom_row = (int)(offset_y + Pheight-1) / cell_size;
	int top_row = (int)(offset_y) / cell_size;
	int left_col = (int)(entity_x) / cell_size;
	int right_col = (int)(entity_x + Pwidth-1) / cell_size;
	int mid_col = (int)(entity_x + Pwidth / 2) / cell_size;

	// Clamp to valid bounds (0-13 rows, 0-17 cols)
	if (bottom_row < 0) bottom_row = 0;
	if (bottom_row >= 14) bottom_row = 13;
	if (top_row < 0) top_row = 0;
	if (top_row >= 14) top_row = 13;
	if (left_col < 0) left_col = 0;
	if (left_col >= 18) left_col = 17;
	if (right_col < 0) right_col = 0;
	if (right_col >= 18) right_col = 17;
	if (mid_col < 0) mid_col = 0;
	if (mid_col >= 18) mid_col = 17;

	char bottom_left_down = lvl[bottom_row][left_col];
	char bottom_right_down = lvl[bottom_row][right_col];
	char bottom_mid_down = lvl[bottom_row][mid_col];

	//predicted cells above the player
	char top_right_up = lvl[top_row][right_col];
	char top_mid_up = lvl[top_row][mid_col];
	char top_left_up = lvl[top_row][left_col];


	//Lower Vertical Collision cases when the player is falling 

	if (velocityY>=0){ //falling

		bool feetonBorder = (bottom_left_down == '#' || bottom_right_down == '#' || bottom_mid_down == '#');

        // bool feetonSlope = (bottom_left_down == )
		int YofPlatformTop = ((int)((offset_y+Pheight-1)/cell_size))*cell_size;

		/*
			how i calculated platform's Top in terms of Y Pixels;
			a = offset_y + Pheight is the predicted feet position of our player
			a-1 to fix the difference between the way row and their respective pixels are treated

			diving by cell_size gives a float e.g. 1.79 something; basically .79 is quantity in terms of rows that we have 
			penetrated inside the platform as we calculated this via predicted feet location; 

			so when we static cast it to int, the penetrated quantity is truncated and the simple row index where the platform's top is 
			is achieved in pixels by multiplying back by cell size. 

			rows	  pixels
			 0		0-63
			1		64-127
			 2		128-191

			if the platform was built at row 2, its top pixel is 128 and so on
			if the player's feet are at 140, then 139/64 into int gives 2 and 2*64 gives 128 aka the top pixel of row 2; so rather than 
			moving inside platform at row 2, i pushed it to its top 

			-1 is basically for this that if my player is at y = 0 but his height is 64, then it should be at row 0 but is considered at row 0 was 0-63
			so this is just the sort of discrepancy remover between 0-63 indexes of pixels and direct 64 value; 

		*/
	

	bool feetonPlatform = ((bottom_left_down == '-' || bottom_right_down == '-' || bottom_mid_down == '-')

	&& ((entity_y + Pheight)<=(YofPlatformTop+5))); //adding +50 just for the top most platform to make the the jump smoother

	//player_y + Pheight give me to coordinate of player's feet
	// i compare those coordinates with (int)player_y + height/ cellsize * cellsize
	// the latter is the platform's bottom y-coordinate rounded
	// if the player's feet become less (upper) than the platform's base, we align it to top of platform

		if(feetonBorder || (feetonPlatform && !dropInput)){		
			// if the player is at any of the platform/ ground, then no need to apply gravity to its vy;
			{
				onGround = true;
				velocityY = 0; //stop downward motion at the platform

				//aligning player above the platform
				
				entity_y = (int)((offset_y+Pheight-1)/cell_size)*cell_size - Pheight;
				/*
				offsety + playerheight -1 is the total depth the player can go to; div by cell size and static cast gives a proper row index
				which is converted back to player_y stuff;

				offset_y is the (0, 0) of the predicted bouding box of player; it tells me where the predicted position y starts
				offset_y + player height -1 will give me the total height of the bounding box below from that predicted position
				dividing by cell size and then type casting gave me a estimate of where this player is on the lvl grid; type casting allows it
				to round down so that it doesnt penetrate into an index where my block would be
				but i dont need it in lvl array rather pixels; so multiplying back by cell size to get pixels and subtracting the height again
				to get the player's y in terms of the exact offset (new 0, 0)*/

				//can also be done in this way
				//int cell_col = (int)((offset_y + Pheight)/cell__size));
				//player_y = cell_col*cell_size - Pheight;
			}
		}

			else
			{
				onGround = false;
				entity_y = offset_y; //while in air, move the player to predicted y
				
				velocityY += gravity; //vy starts to become -19, -18, -17 and so on
				if (velocityY >= terminal_Velocity) velocityY = terminal_Velocity; //clamping to terminal velocity
			}
		}

	else{ //jumping up

		//when vy is negative, the body is moving up on our grid because jumpstrength is neg
		//upper collision cases

		bool collidedSolidBlock = (top_right_up == '#' || top_mid_up == '#' || top_left_up == '#');

		// bool collidedOneWayPlatform = (top_right_up == '-' || top_mid_up == '-' || top_left_up == '-');

		// bool StopUpwardmotion = false;

		if (collidedSolidBlock){
			velocityY = 0;
			//if colliding at the borders or hasnt collided any one way platform yet
			
			//row 1 is 0-63 pixels; if the offset_y is at the 120th pixel for example, then 120/cell_size is 1.something; 
			// if we type cast it to int, it becomes 1 and if +1 is added to this int then 2 is derived which is 128 pixel; 
			// so we can change the player's y to 128 if its collides; hence, rather than getting inside the block, which it would have done at 120, we 
			// reflected it to 128th pixel; hence, the player's bounding box's top right is now at 128 and 
			int cell_row = (int)(offset_y/cell_size); //in upper, head collision, i dont need the feet to calculate the row index
			
			entity_y = (cell_row+1)*cell_size; // at head collision, i will send the player down one row vertically and then convert back to pixels for player's y

		}

		else{
			entity_y = offset_y;
			velocityY += gravity;
		}

		onGround = false;

	}

}

void printHorizontalBlocks(char** &lvl, int H, int W, int x_len){
	//this assigns # according to the indexes called in the arguments and hence blocks
	// are printed at those indexes via other the when passed in the display level function
	int c = 0;
	if (W>=18){
		W = 18;
		while(c<=x_len){
			lvl[H][W] = '#';
			W--; c++;
	}
	}
	else {
		while(c<x_len){
		lvl[H][W] = '#';
		W++; c++;
	}
	}
	
}

void printVerticalBlocks(char** &lvl, int H, int W, int y_len){
	//assigning # according to the indexes called in the arguments and hence blocks
	// are printed at those indexes via other function when passed in the display level function
	int c = 0;
	if (H>17){
		H = 17;
		while(c<=y_len){
			lvl[H][W] = '#';
			H--; c++;
	}
	}

	else {
		while((c<y_len)&&(H<=17)){
		lvl[H][W] = '#';
		H++; c++;
	}
	}
}

void oneWayPlatforms(char **lvl, int Height, int Width, int x_length){
	int c = 0;
	while(c<x_length){
		lvl[Height][Width] = '-';
		Width++;c++;
	}
}

//Platform functions for level 1
void createlevel1Platforms(char**lvl){
    //borders
	printHorizontalBlocks(lvl, 0, 0, 18); //start from h =0, w=0, and put 18 # in lvl array one after another.
	printHorizontalBlocks(lvl, 13, 0, 18);
	printVerticalBlocks(lvl, 1, 0, 12);
	printVerticalBlocks(lvl, 1, 17, 12);	
	//upper platform
	oneWayPlatforms(lvl, 3, 5, 7);
	//left platform
	oneWayPlatforms(lvl, 6, 1, 4);
	oneWayPlatforms(lvl, 9, 1, 4);

	//right platform
	oneWayPlatforms(lvl, 6, 12, 5);
	oneWayPlatforms(lvl, 9, 12, 5);

	//bottom straigth wall and its platform
	printVerticalBlocks(lvl, 9, 8, 5);
	oneWayPlatforms(lvl, 8, 7, 3);
}








/////////////////////////////////////////////////////////////////////////////////////
//LEVEL 2 Function

 void generate_level_2(char** lvl, int height, int width) {
    // Clear prev linner layout excluding the borders
    for (int i = 1; i < height - 1; i++) {
        for (int j = 1; j < width - 1; j++) {
            lvl[i][j] = ' ';
        }
    }
    
    // Generate central terrain (hill or valley)
    int hill_or_valley = rand() % 2;   // 0 is for hill, 1 for valley
    
    if (hill_or_valley == 0) {
        // Hill has three components: slopes up, flat top, slopes down
        int slope_len = 3;         // x axis
        int flat_len = 3;
        int start_col = (width - (slope_len * 2 + flat_len)) / 2;   //centering it on screen by dividing the leftover space by 2
        int r = 12;      // base is one row above the bottom column
        int c = start_col;
        
        // Slope up section
        for (int i = 0; i < slope_len; i++) {
            lvl[r][c] = 'U';
            for (int fill_rows = r + 1; fill_rows <= 12; fill_rows++) {   
                lvl[fill_rows][c] = '#';
            }
            c++;   // to move right and up
            r--;
        }
        
        // Base fill for slope up
        lvl[12][start_col] = 'U';
        for (int col = start_col + 1; col < start_col + slope_len; col++) {
            lvl[12][col] = '#';
        }
        
        // Flat top
        for (int i = 0; i < flat_len; i++) {
            lvl[r+1][c++] = '-';
        }
        
        // Slope down section
        r++;    // move back to the flat top row; ie from r=9 to r=10
        int down_start_col = c;
        int down_end_row = r + slope_len - 1;  //12
        for (int i = 0; i < slope_len; i++) {
            lvl[r][c] = 'D';
            for (int fill_rows= r + 1; fill_rows<= down_end_row && fill_rows < 13; fill_rows++) {
                lvl[fill_rows][c] = '#';
            }
            c++;
            if (i < slope_len - 1) r++;   // move down only if current iteration is not the last so that r stays 12 by the end of the loop
        }
        
        // Base fill for slope down
        for (int col = down_start_col; col < down_start_col + slope_len - 1; col++) {
            lvl[12][col] = '#';
        }
        lvl[12][down_start_col + slope_len - 1] = 'D';
    }
    else {
        // Valley: slopes down, flat bottom, slopes up
        int slope_len = 3, flat_len = 4;
        int start_col = (width - (slope_len * 2 + flat_len)) / 2;
        int r = 9, c = start_col;
        
        // Slope down section
        int down_start_col = c;
        int down_end_row = r + slope_len - 1;
        for (int i = 0; i < slope_len; i++) {
            lvl[r][c] = 'D';
            for (int fill_rows = r + 1; fill_rows <= down_end_row && fill_rows < 13; fill_rows++) {   // starting the filler blocks one row below the slop sprite
                lvl[fill_rows][c] = '#';
            }
            c++;
            r++;
        }
        
        // Base fill for slope down
        for (int col = down_start_col; col < down_start_col + slope_len; col++) {
            lvl[12][col] = '#';
        }
        
        // Flat bottom
        for (int i = 0; i < flat_len; i++) {
            lvl[r][c++] = '-';
        }
        
        // Slope up section
        r--;                  // place sprite one row above the flat bottom row
        int up_end_row = r + slope_len - 1;
        for (int i = 0; i < slope_len; i++) {
            lvl[r][c] = 'U';
            for (int fill_rows = r + 1; fill_rows <= up_end_row && fill_rows < 13; fill_rows++) {
                lvl[fill_rows][c] = '#';
            }
            c++;
            if (i < slope_len - 1) r--;
        }
    }
    
    // Additional platforms based on layout
    int seed_value = rand() % 4;  // 4 different layouts
    
    
    
    switch (seed_value) {
        case 0:
            // Top left platform
            for (int c = 3; c <= 5; c++) {
                lvl[3][c] = '-';
            }
            
            // Middle left: flat section + slope up
            {
                int slope_start_row = 6;
                int base_row = 7;
                int base_col = 3;
                int flat_len = 3;
                int slope_len = 3;
                
                // Flat base positioned below slope start
                for (int c = base_col; c < base_col + flat_len; c++) {
                    lvl[base_row][c] = '-';
                }
                
                // Slope up with triangular fill
                int r = slope_start_row;
                int c = base_col + flat_len;
                for (int i = 0; i < slope_len; i++) {
                    lvl[r][c] = 'U';
                    for (int fill_rows = r + 1; fill_rows <= base_row; fill_rows++) {
                        lvl[fill_rows][c] = '#';
                    }
                    c++;
                    r--;
                }
            }
            
            // Top right platform
            for (int c = 14; c <= 16; c++) {
                lvl[4][c] = '-';
            }
            
            break;
            
        case 1:
            // Top right platform
            for (int c = 13; c <= 16; c++) {
                lvl[3][c] = '-';
            }
            
            // Middle right: slope down
            {
                int base_row = 7;
                int start_row = 4;
                int start_col = 10;
                int slope_len = 4;
                
                int r = start_row, c = start_col;
                for (int i = 0; i < slope_len; i++) {
                    lvl[r][c] = 'D';
                    for (int fill_rows = r + 1; fill_rows <= base_row; fill_rows++) {
                        lvl[fill_rows][c] = '#';
                    }
                    c++;
                    r++;
                }
                
                // Base fill at row 12 
                int base_fill_col = start_col - 6;  // 10 - 6 = 4
                for (int col = base_fill_col; col < base_fill_col + 3; col++) {
                    lvl[12][col] = '-';
                }
            }
            
            // Top left platform
            for (int c = 4; c <= 7; c++) {
                lvl[4][c] = '-';
            }
            
            // Middle left platform (solid blocks for proper collision)
            for (int c = 2; c <= 4; c++) {
                lvl[6][c] = '#';
            }
            break;
            
        case 2:
            // Top right: slope up
            {
                int base_row = 5;
                int base_col = 14;
                int slope_len = 3;
                
                int r = base_row, c = base_col;
                for (int i = 0; i < slope_len; i++) {
                    lvl[r][c] = 'U';
                    for (int fill_rows = r + 1; fill_rows <= base_row; fill_rows++) {
                        lvl[fill_rows][c] = '#';
                    }
                    c++;
                    r--;
                }
            }
            
            // Middle left platform
            for (int c = 2; c <= 5; c++) {
                lvl[5][c] = '-';
            }
            
            // Top center platform
            for (int c = 8; c <= 11; c++) {
                lvl[3][c] = '-';
            }
            
            // Middle right platform
            for (int c = 10; c <= 13; c++) {
                lvl[6][c] = '-';
            }
            break;
            
        case 3:
            // Top left platform
            for (int c = 4; c <= 6; c++) {
                lvl[3][c] = '-';
            }
            
            // Middle center platform
            for (int c = 7; c <= 11; c++) {
                lvl[6][c] = '-';
            }
            
            
            // Top right platform
            for (int c = 12; c <= 14; c++) {
                lvl[3][c] = '-';
            }
            break;
    }
    
    // Edge platforms
    if (hill_or_valley == 0) {  // Hill layout
        // Place edge platforms at row 8
        for (int c = 1; c <= 3; c++) {
            lvl[7][c] = '-';
        }
        
        for (int c = 14; c <= 16; c++) {
            lvl[8][c] = '-';
        }
    }
    else {  // Valley layout
        // Keep at row 9 for valley
        for (int c = 1; c <= 3; c++) {
            lvl[9][c] = '#';
        }
        
        for (int c = 14; c <= 16; c++) {
            lvl[9][c] = '#';
        }
    }


}
// proper y pos on ramps
float adjusting_Ypos_for_ramps(char** lvl, float sprite_x, float sprite_y, int sprite_height, int sprite_width, const int cell_size, const int height) {
     // sprites current grid coordinates
    int sprite_row = (int)(sprite_y) / cell_size;
    int mid_col = (int)(sprite_x + sprite_width / 2) / cell_size;     //horizontal center of sprite
    
    // Bounds checking to prevent segmentation faults
    if (mid_col < 0) mid_col = 0;
    if (mid_col >= 18) mid_col = 17;
    if (sprite_row < 0) sprite_row = 0;
    if (sprite_row >= height) sprite_row = height - 1;
    
    // Check the platform directly below the sprites current pos
    int platform_row = sprite_row + 1;
    if (platform_row >= height) {
        return sprite_y;  // No change if at bottom
    }
    
    // Check if standing on a slope
    char below = lvl[platform_row][mid_col];      
    
    if (below == 'U' || below == 'D') {
        // Calculate pixel offset within the cell (0 to cell_size-1)
        float x_offset_in_cell = fmod(sprite_x + sprite_width / 2, cell_size);
        
        if (below == 'U') {
            // Y offset decreases as you move right across the cell
            float slope_height_offset = (cell_size - x_offset_in_cell) - 10;
            return (platform_row * cell_size) + slope_height_offset - sprite_height;
        }
        
        if (below == 'D') {
            // Y offset increases as you move right across the cell
            float slope_height_offset = x_offset_in_cell - 10;
            return (platform_row * cell_size) + slope_height_offset - sprite_height;
        }
    }
    return sprite_y;   // Only adjust if on a slope, not on flat blocks
}
bool is_valid_spawn_position(char** lvl, int row, int col, int height, int width) {
    // Check boundaries
    if (row < 1 || row >= height - 1 || col < 1 || col >= width - 1) {
        return false;
    }
    
    // No-spawn zone: Hill interior (row 12, columns 7-9) - enclosed under flat top
    if (row == 12 && col >= 7 && col <= 9) {    // restricted area in both Hill and Valley layout so no need for additional check
        return false;
    }
    
    // No-spawn zone: Valley edge regions (row 12, columns 1-3 and 14-16)
    // Only restrict if actually enclosed (check for blocks above at row 9)
    if (row == 12 && col >= 1 && col <= 3){
        if (lvl[9][col] == '#') {
            return false;  // Enclosed in valley
        }
    }
    
    if (row == 12 && col >= 14 && col <= 16) {
        if (lvl[9][col] == '#') {
            return false;  // Enclosed in valley
        }
    }
    
    // Check current pos: should be empty
    if (lvl[row][col] != ' ') {
        return false;
    }
    
    // Check if there's at least one empty space above the current pos
    if (row > 0 && lvl[row - 1][col] != ' ') {
        return false;
    }
    
    if (row + 1 < height) {
        char below = lvl[row + 1][col];
        // allow spawning only if flat platform below
        if (below == '#' || below == '-') {
            return true;                          // valid spawn pos
        }
    }
    return false;  
}
void scan_valid_SpawnPts(char** lvl, int valid_rows[], int valid_cols[], int& valid_SpawnPts_size, const int height, const int width) {
    valid_SpawnPts_size = 0;
    
    for (int row = 1; row < height - 1; row++) {  // Include all rows except border
        for (int col = 1; col < width - 1; col++) {  // Avoid borders
            if (is_valid_spawn_position(lvl, row, col, height, width)) {
                valid_rows[valid_SpawnPts_size] = row;
                valid_cols[valid_SpawnPts_size] = col;
                valid_SpawnPts_size++;
            }
        }
    }
}

void randomized_enemy_pos(char** lvl, float eX[], float eY[], const int num_points, const int cell_size, const int height, const int width) {
    // Build a pool of all valid spawn positions ONCE
    const int MAX_SpawnPos_size = 200;     //Max possible valid positions array size is set here ; the total pos are (interior rows) * (interior cols)= 12* 16= 192 
    int valid_rows[MAX_SpawnPos_size];
    int valid_cols[MAX_SpawnPos_size];
    int valid_SpawnPts_size = 0;
    // calls the function to fill up the valid row/col arrays with valid positions
    scan_valid_SpawnPts(lvl, valid_rows, valid_cols, valid_SpawnPts_size, height, width);
    

    // Simple shuffle: swap each position with a random position
    for (int i = valid_SpawnPts_size - 1; i > 0; i--) {
        int j = rand() % (i + 1);  // Random index from 0 to i (inclusive) since i val decreases every iteration, so we get shrinking range for rand
                                    // ensuring no pos alr swapped gets swapped again 
        int temp_row = valid_rows[i];
        int temp_col = valid_cols[i];
        valid_rows[i] = valid_rows[j];
        valid_cols[i] = valid_cols[j];
        valid_rows[j] = temp_row;
        valid_cols[j] = temp_col;
    }
    
    // Assign first num_points positions ( req no of enemy spawn points) from shuffled pool
    for (int i = 0; i < num_points && i < valid_SpawnPts_size; i++) {
        eX[i] = valid_cols[i] * cell_size;
        eY[i] = valid_rows[i] * cell_size;
    }
} 
void player_gravity_vertical_collisions_2(char** lvl, float& offset_y, float& velocityY, bool& onGround, 
	const float& gravity, float& terminal_Velocity,
	 float& player_x, float& player_y,
	const int cell_size, int& Pheight, int& Pwidth, bool dropInput)
{
	offset_y = player_y + velocityY;

//offset_y is the predicted next position in terms of y of the player

	//lvl [][] had integer indexes array in terms of height and width not pixels; 
	//predictive characters of y's next

	//predicted Cells below the player
	// Bounds checking to prevent segmentation faults
	int bottom_row = (int)(offset_y + Pheight-1) / cell_size;
	int top_row = (int)(offset_y) / cell_size;
	int left_col = (int)(player_x) / cell_size;
	int right_col = (int)(player_x + Pwidth-1) / cell_size;
	int mid_col = (int)(player_x + Pwidth / 2) / cell_size;

	// Clamp to valid bounds (0-13 rows, 0-17 cols)
	if (bottom_row < 0) bottom_row = 0;
	if (bottom_row >= 14) bottom_row = 13;
	if (top_row < 0) top_row = 0;
	if (top_row >= 14) top_row = 13;
	if (left_col < 0) left_col = 0;
	if (left_col >= 18) left_col = 17;
	if (right_col < 0) right_col = 0;
	if (right_col >= 18) right_col = 17;
	if (mid_col < 0) mid_col = 0;
	if (mid_col >= 18) mid_col = 17;

	char bottom_left_down = lvl[bottom_row][left_col];
	char bottom_right_down = lvl[bottom_row][right_col];
	char bottom_mid_down = lvl[bottom_row][mid_col];

	//predicted cells above the player
	char top_right_up = lvl[top_row][right_col];
	char top_mid_up = lvl[top_row][mid_col];
	char top_left_up = lvl[top_row][left_col];


	//Lower Vertical Collision cases when the player is falling 

	if (velocityY>=0){ //falling

		bool feetonBorder = (bottom_left_down == '#' || bottom_right_down == '#' || bottom_mid_down == '#');
		
		bool feetonSlope = false;  // gravity function should not handle slope logic

		int YofPlatformTop = ((int)((offset_y+Pheight-1)/cell_size))*cell_size;
	

	bool feetonPlatform = ((bottom_left_down == '-' || bottom_right_down == '-' || bottom_mid_down == '-')

	&& ((player_y + Pheight)<=(YofPlatformTop+50))); //adding +50 just for the top most platform to make the the jump smoother

	//player_y + Pheight give me to coordinate of player's feet
	// i compare those coordinates with (int)player_y + height/ cellsize * cellsize
	// the latter is the platform's bottom y-coordinate rounded
	// if the player's feet become less (upper) than the platform's base, we align it to top of platform

		if(feetonBorder || feetonSlope || (feetonPlatform && !dropInput)){		
			// if the player is at any of the platform/ ground, then no need to apply gravity to its vy;
			{
				onGround = true;
				velocityY = 0; //stop downward motion at the platform

				//aligning player above the platform
				
				player_y = (int)((offset_y+Pheight-1)/cell_size)*cell_size - Pheight;
				
			}
		}

			else
			{
				onGround = false;
				player_y = offset_y; //while in air, move the player to predicted y
				
				velocityY += gravity; //vy starts to become -19, -18, -17 and so on
				if (velocityY >= terminal_Velocity) velocityY = terminal_Velocity; //clamping to terminal velocity
			}
		}

	else{ //jumping up

		//when vy is negative, the body is moving up on our grid because jumpstrength is neg
		//upper collision cases

		bool collidedSolidBlock = (top_right_up == '#' || top_mid_up == '#' || top_left_up == '#');

		// Check for one-way platforms when jumping up
		bool collidedOneWayPlatform = (top_right_up == '-' || top_mid_up == '-' || top_left_up == '-');
		
		// Check if sprite's center is below the one-way platform
		// If center is below, allow passing through (jumping from below)
		// If center is at/above, block (already on the platform)
		float sprite_center_y = player_y + Pheight / 2;
		int platform_y = ((int)(offset_y / cell_size)) * cell_size;
		bool center_below_platform = (sprite_center_y > platform_y);

		if (collidedSolidBlock){
			velocityY = 0;
		
			int cell_row = (int)(offset_y/cell_size); //in upper, head collision, i dont need the feet to calculate the row index
			
			player_y = (cell_row+1)*cell_size; // at head collision, i will send the player down one row vertically and then convert back to pixels for player's y

		}
		// Block at one-way platform if sprite's center is at or above it (already on platform)
		else if (collidedOneWayPlatform && !center_below_platform){
			velocityY = 0;
			int cell_row = (int)(offset_y/cell_size);
			player_y = (cell_row+1)*cell_size;
		}
		else{
			player_y = offset_y;
			velocityY += gravity;
		}

		onGround = false;
		
	}

}
void check_and_handle_slope(char** lvl, float& sprite_x, float& sprite_y, int SpriteHeight, int SpriteWidth, int cell_size, 
                             bool& is_on_slope, char& current_slope_type, float slope_slide_speed, bool& keys_disabled_on_slope) {
    
    // Getting sprite's foot position
    float foot_y = sprite_y + SpriteHeight;
    float left_x = sprite_x;
    float right_x = sprite_x + SpriteWidth - 1;
    float center_x = sprite_x + SpriteWidth / 2.0f;
    
    // Checking points under the sprite's feet for slope detection
    int center_col = (int)(center_x / cell_size);
    int left_col = (int)(left_x / cell_size);
    int right_col = (int)(right_x / cell_size);
    int foot_row = (int)(foot_y / cell_size);
    
    // Also checking one row above feet to catch if player is embedded in slope
    int body_row = (int)((sprite_y + SpriteHeight - 10) / cell_size);
    
    // Bounds check
    if (foot_row < 0 || foot_row >= 14 || center_col < 0 || center_col >= 18) {
        is_on_slope = false;
        keys_disabled_on_slope = false;
        return;
    }
    
    // Checking tiles at left foot, center foot, and right foot positions
    char tile_center = (center_col >= 0 && center_col < 18 && foot_row >= 0 && foot_row < 14) ? lvl[foot_row][center_col] : ' ';
    char tile_left = (left_col >= 0 && left_col < 18 && foot_row >= 0 && foot_row < 14) ? lvl[foot_row][left_col] : ' ';
    char tile_right = (right_col >= 0 && right_col < 18 && foot_row >= 0 && foot_row < 14) ? lvl[foot_row][right_col] : ' ';
    
    // Also checking body position to detect if embedded
    char tile_body_center = (center_col >= 0 && center_col < 18 && body_row >= 0 && body_row < 14) ? lvl[body_row][center_col] : ' ';
    char tile_body_left = (left_col >= 0 && left_col < 18 && body_row >= 0 && body_row < 14) ? lvl[body_row][left_col] : ' ';
    char tile_body_right = (right_col >= 0 && right_col < 18 && body_row >= 0 && body_row < 14) ? lvl[body_row][right_col] : ' ';
    
    // Find if any of these positions is on a slope
    char tile_under_feet = ' ';
    int slope_col = center_col;
    int slope_row = foot_row;
    
    // Priority: centre first for smooth sliding, then check others for embedding prevention
    if (tile_center == 'U' || tile_center == 'D') {
        tile_under_feet = tile_center;
        slope_col = center_col;
        slope_row = foot_row;
    } else if (tile_left == 'U' || tile_left == 'D') {
        tile_under_feet = tile_left;
        slope_col = left_col;
        slope_row = foot_row;
    } else if (tile_right == 'U' || tile_right == 'D') {
        tile_under_feet = tile_right;
        slope_col = right_col;
        slope_row = foot_row;
    } else if (tile_body_center == 'U' || tile_body_center == 'D') {
        tile_under_feet = tile_body_center;
        slope_col = center_col;
        slope_row = body_row;
    } else if (tile_body_left == 'U' || tile_body_left == 'D') {
        tile_under_feet = tile_body_left;
        slope_col = left_col;
        slope_row = body_row;
    } else if (tile_body_right == 'U' || tile_body_right == 'D') {
        tile_under_feet = tile_body_right;
        slope_col = right_col;
        slope_row = body_row;
    }
    
    // keep a check if player is on or near a slope tile
    if (tile_under_feet == 'U' || tile_under_feet == 'D') {
        is_on_slope = true;
        current_slope_type = tile_under_feet;
        
        // Calculate Y position on slope surface using center X position
        float x_in_cell = center_x - (slope_col * cell_size);
        float ratio = x_in_cell / cell_size;  // 0.0 to 1.0
        
        float cell_top_y = slope_row * cell_size;
        float target_y;
        
        if (tile_under_feet == 'U') {
            // Up slope:  climbs rightward
            target_y = cell_top_y + cell_size - (ratio * cell_size) - SpriteHeight;
        } else {
            // Down slope: descends rightward
            target_y = cell_top_y + (ratio * cell_size) - SpriteHeight;
        }
        
        // always snap to slope surface 
        sprite_y = target_y;
            
    
        //Upward slope behaviour
        if (tile_under_feet == 'U') {
            bool pressing_right = Keyboard::isKeyPressed(Keyboard::Right);
            bool pressing_left = Keyboard::isKeyPressed(Keyboard::Left);
            
            if (pressing_right || pressing_left) {
                // Allow keyboard control while moving
                keys_disabled_on_slope = false;
            } else {
                // Auto slide down
                keys_disabled_on_slope = true;
                sprite_x -= slope_slide_speed * 1.0f;  // slide speed
                
                // Update position after sliding
                center_x = sprite_x + SpriteWidth / 2.0f;
                int new_col = (int)(center_x / cell_size);
                
                if (new_col < 0 || new_col >= 18) {
                    is_on_slope = false;
                    keys_disabled_on_slope = false;
                    return;
                }
                
                char tile_now = lvl[slope_row][new_col];
                if (tile_now == 'U') {
                    // Still on slope, recalculate Y
                    x_in_cell = center_x - (new_col * cell_size);
                    ratio = x_in_cell / cell_size;
                    sprite_y = cell_top_y + cell_size - (ratio * cell_size) - SpriteHeight;
                } else {
                    // Left the slope
                    is_on_slope = false;
                    keys_disabled_on_slope = false;
                }
            }
        }
            
        
        // Downward slope behaviour
    
        else if (tile_under_feet == 'D') {
            bool pressing_right = Keyboard::isKeyPressed(Keyboard::Right);
            bool pressing_left = Keyboard::isKeyPressed(Keyboard::Left);
            
            if (pressing_right || pressing_left) {
                // Allow keyboard control while moving
                keys_disabled_on_slope = false;
            } else {
                // Auto-slide right, down the slope
                keys_disabled_on_slope = true;
                sprite_x += slope_slide_speed * 1.2f; 
                
                center_x = sprite_x + SpriteWidth / 2.0f;
                int new_col = (int)(center_x / cell_size);
                
                if (new_col < 0 || new_col >= 18) {
                    is_on_slope = false;
                    keys_disabled_on_slope = false;
                    return;
                }
                
                char tile_now = lvl[slope_row][new_col];
                if (tile_now == 'D') {
                    // Still on slope,recalculate Y
                    x_in_cell = center_x - (new_col * cell_size);
                    ratio = x_in_cell / cell_size;
                    sprite_y = cell_top_y + (ratio * cell_size) - SpriteHeight;
                } else {
                    // Left the slope
                    is_on_slope = false;
                    keys_disabled_on_slope = false;
                }
            }
        }
        
    } else {
        // Not on a slope tile anymore, restore the normal motion
        is_on_slope = false;
        keys_disabled_on_slope = false;
    }
}

void ghost_horizontal_motion_2(char** lvl, const int cell_size, float& offset_x, float& velocityX, 
                            int& Eheight, int& Ewidth, float& enemy_x, float& enemy_y) {
    
    // Calculate predicted next position
    offset_x = enemy_x + velocityX;
    
    // Determine which side we're checking based on velocity direction
    bool moving_right = (velocityX > 0);
    
    // Get check positions for the predicted location
    int check_x = moving_right ? (int)(offset_x + Ewidth) / cell_size : (int)(offset_x) / cell_size;
    int top_y = (int)(enemy_y) / cell_size;
    int mid_y = (int)(enemy_y + Eheight/2) / cell_size;
    int bottom_y = (int)(enemy_y + Eheight - 1) / cell_size;
    int floor_y = (int)(enemy_y + Eheight) / cell_size;
    
    // Bounds check to prevent array access errors
    if (check_x < 0 || check_x >= 18 || top_y < 0 || top_y >= 14) {
        velocityX = -velocityX;
        return;
    }
    
    // Check tiles at predicted position
    char tile_top = lvl[top_y][check_x];
    char tile_mid = (mid_y < 14) ? lvl[mid_y][check_x] : ' ';
    char tile_bottom = (bottom_y < 14) ? lvl[bottom_y][check_x] : ' ';
    char tile_floor = (floor_y < 14) ? lvl[floor_y][check_x] : ' ';
    
    // Check for wall collision (solid blocks or slope sides)
    bool wall_collision = (tile_top == '#' || tile_top == 'U' || tile_top == 'D' ||
                          tile_mid == '#' || tile_mid == 'U' || tile_mid == 'D' ||
                          tile_bottom == '#' || tile_bottom == 'U' || tile_bottom == 'D');
    
    // Check for ledge (no floor below)
    bool ledge_detected = (tile_floor != '#' && tile_floor != '-');
    
    // Check for stepping onto slope from side
    bool stepping_onto_slope = (tile_bottom == 'U' || tile_bottom == 'D');
    
    // Reverse direction if any obstacle detected
    if (wall_collision || ledge_detected || stepping_onto_slope) {
        velocityX = -velocityX;
    } else {
        // Safe to move
        enemy_x += velocityX;
    }
}
void skeleton_horizontal_motion_2(char** lvl, const int cell_size, float& offset_x, float& velocityX, 
                                int& Eheight, int& Ewidth, float& enemy_x, float& enemy_y) {
    
    // Calculate predicted next position
    offset_x = enemy_x + velocityX;
    
    // Determine which side we're checking based on velocity direction
    bool moving_right = (velocityX > 0);
    
    // Get check positions for the predicted location
    int check_x = moving_right ? (int)(offset_x + Ewidth) / cell_size : (int)(offset_x) / cell_size;
    int top_y = (int)(enemy_y) / cell_size;
    int mid_y = (int)(enemy_y + Eheight/2) / cell_size;
    int enemy_row = (int)(enemy_y / cell_size);
    
    // Bounds check to prevent array access errors
    if (check_x < 0 || check_x >= 18 || top_y < 0 || top_y >= 14) {
        velocityX = -velocityX;
        return;
    }
    
    // Check tiles at predicted position
    char tile_top = lvl[top_y][check_x];
    char tile_mid = (mid_y < 14) ? lvl[mid_y][check_x] : ' ';
    
    // Check for wall collision (solid blocks or slope sides)
    bool wall_collision = (tile_top == '#' || tile_top == 'U' || tile_top == 'D' ||
                          tile_mid == '#' || tile_mid == 'U' || tile_mid == 'D');
    
    // Check for stepping onto slope from side
    int bottom_y = (int)(enemy_y + Eheight - 1) / cell_size;
    char tile_bottom = (bottom_y < 14) ? lvl[bottom_y][check_x] : ' ';
    bool stepping_onto_slope = (tile_bottom == 'U' || tile_bottom == 'D');
    
    // Ledge detection only for skeletons on row 6 and below
    bool ledge_detected = false;
    if (enemy_row > 5) {
        int floor_y = (int)(enemy_y + Eheight) / cell_size;
        char tile_floor = (floor_y < 14) ? lvl[floor_y][check_x] : ' ';
        ledge_detected = (tile_floor != '#' && tile_floor != '-');
    }
    
    // Reverse direction if any obstacle detected
    if (wall_collision || ledge_detected || stepping_onto_slope) {
        velocityX = -velocityX;
    } else {
        // Safe to move
        enemy_x += velocityX;
    }
}
void skeleton_jump_decision_2(char** lvl, float& velocityX, float& velocityY, bool onGround, 
                            float skeleton_x, float skeleton_y, int cell_size, int height, 
                            int width, int& jump_cooldown) {
    
    // Cooldown check
    if (jump_cooldown > 0) {
        jump_cooldown--;
        return;
    }
    
    // Must be on ground and not already jumping
    if (!onGround || velocityY < 0)
        return;
    
    // Get skeleton's grid position
    int skel_col = (int)(skeleton_x / cell_size);
    int skel_row = (int)(skeleton_y / cell_size);
    
    // Bounds check
    if (skel_row < 0 || skel_row >= height || skel_col < 0 || skel_col >= width)
        return;
    
    // Dont jump upward if on top/upper rows (row 5 or above)
    // This prevents enemies on rows 3, 4, 5 from jumping and hitting ceiling
    if (skel_row <= 5) {
        return;  // No jumping at all from these rows - they'll fall naturally when walking off
    }
    
    // Check for ceiling clearance (need 3 blocks above to jump safely)
    for (int i = 1; i <= 3; i++) {
        if (skel_row - i < 0)
            return;  // Too close to top
        
        char tile_above = lvl[skel_row - i][skel_col];
        if (tile_above == '#' || tile_above == '-')
            return;  // Ceiling blocks jump path
    }
    
    // Search for platform above (2-3 blocks up, within ±1 column)
    bool platform_found = false;
    int platform_distance = 0;
    
    for (int dy = 2; dy <= 3; dy++) {
        int target_row = skel_row - dy;
        
        // Skip if out of bounds (but allow all valid rows now)
        if (target_row < 1 || target_row >= height)
            continue;
        
        // Check adjacent columns (left, center, right)
        for (int dx = -1; dx <= 1; dx++) {
            int target_col = skel_col + dx;
            
            if (target_col < 0 || target_col >= width)
                continue;
            
            // Check for platform with landing space above it
            char tile = lvl[target_row][target_col];
            bool has_platform = (tile == '#' || tile == '-');
            
            char tile_above = (target_row - 1 >= 0) ? lvl[target_row - 1][target_col] : ' ';
            bool has_space = (tile_above != '#' && tile_above != '-');
            
            if (has_platform && has_space) {
                platform_found = true;
                platform_distance = dy;
                break;
            }
        }
        
        if (platform_found)
            break;
    }
    
    // Check for gaps ahead (to jump across small gaps)
    bool gap_ahead = false;
    int move_dir = (velocityX > 0) ? 1 : -1;
    
    if (skel_col + move_dir >= 0 && skel_col + move_dir < width && skel_row + 1 < height) {
        char tile_ahead = lvl[skel_row + 1][skel_col + move_dir];
        bool no_floor = (tile_ahead != '#' && tile_ahead != '-');
        
        if (no_floor && skel_col + (move_dir * 2) >= 0 && skel_col + (move_dir * 2) < width) {
            char tile_landing = lvl[skel_row + 1][skel_col + (move_dir * 2)];
            gap_ahead = (tile_landing == '#' || tile_landing == '-');
        }
    }
    
    // Jump execution with appropriate strength
    const float jump_strength = -38.0f;
    
    // Jump to platform above (moderate frequency for better dispersion)
    if (platform_found && rand() % 100 < 10) {  // 10% chance per frame
        velocityY = jump_strength * 0.7f;  // Moderate jump
        jump_cooldown = 60 + rand() % 120;  // 1-3 second cooldown
        return;
    }
    
    // Jump across gaps
    if (gap_ahead && rand() % 100 < 8) {  // 8% chance
        velocityY = jump_strength * 0.5f;  // Small jump
        jump_cooldown = 60 + rand() % 90;  // 1-2.5 second cooldown
        return;
    }
    
    // Random jump for variety
    if (rand() % 300 < 2) {  // 0.7% chance
        velocityY = jump_strength;  // Full strength jump
        jump_cooldown = 120 + rand() % 120;  // 2-4 second cooldown
        return;
    }
}
///////////////////////////////////////////////////////////////////////////////////////////////

//Above are level 2 functions below are for level 1


//level one enemy spawing functions
bool spawn_enemy(char** lvl,float& ghost_x,float& ghost_y,float spawn_point_x,float spawn_point_y,int cell_size,int screen_height_cells,int screen_width_cells)
{   int col=spawn_point_x/cell_size;                     // pixels to indices conversion
    int row=spawn_point_y/cell_size;

if(row<0 || row>=screen_height_cells-1 || col<0 || col>=screen_width_cells){          /*boundary check. the last valid row index that it should check for is height -2, bec that'd make both the bools true.
                                                                              but for height-1, the second would cause segmentation fault
                                                                              eg: height=5; valid row is 3 for spawning, while checking for row 4 (last index of array/last row) would give segmentation fault
                                                                              */
                                                                              // for the columns, we are not looking for (col + 1) 
return false;
}
    bool isEmpty=(lvl[row][col]!='#' && lvl[row][col]!='-');              // check for valid positions
    bool isFloor=(lvl[row + 1][col]=='#' || lvl[row + 1][col]=='-');

if(isEmpty && isFloor){  
ghost_x=col*cell_size;                    // set ghost position in pixels
ghost_y=row*cell_size;
return true;
}
return false;
}


void ghost_horizontal_motion( char** lvl, const int cell_size, float& offset_x, float& velocityX, int& Eheight, int& Ewidth, float& enemy_x, float& enemy_y){
    offset_x=enemy_x+velocityX;
    bool collision_detected=false;
    if(velocityX>0){                                             // motion in +ve x drectiom
    //Predicted Cells to the right of the enemy
    // Bounds checking to prevent segmentation faults
    int top_row = (int)(enemy_y) / cell_size;
    int mid_row = (int)(enemy_y + Eheight/2) / cell_size;
    int bottom_row = (int)(enemy_y + Eheight - 1) / cell_size;
    int floor_row = (int)(enemy_y + Eheight) / cell_size;
    int right_col = (int)(offset_x + Ewidth) / cell_size;
    
    if (top_row < 0) top_row = 0;
    if (top_row >= 14) top_row = 13;
    if (mid_row < 0) mid_row = 0;
    if (mid_row >= 14) mid_row = 13;
    if (bottom_row < 0) bottom_row = 0;
    if (bottom_row >= 14) bottom_row = 13;
    if (floor_row < 0) floor_row = 0;
    if (floor_row >= 14) floor_row = 13;
    if (right_col < 0) right_col = 0;
    if (right_col >= 18) right_col = 17;
    
    char top_right=lvl[top_row][right_col];
    char right_mid=lvl[mid_row][right_col];
    char bottom_right=lvl[bottom_row][right_col];
    
     //Check for Ledge at the bottom-right corner
    char floor_bottom_right=lvl[floor_row][right_col];
    bool is_floor_missing=(floor_bottom_right !='#' && floor_bottom_right!='-');

    if(top_right=='#' || right_mid=='#' || bottom_right=='#' || is_floor_missing) {               // right collisions
    velocityX = -velocityX;                   // Reverse direction 
    collision_detected = true;
    }
    }
    else if (velocityX<0){                                        // motion in -ve x direction
    //Predicted Cells to the left of the enemy
    // Bounds checking to prevent segmentation faults
    int top_row = (int)(enemy_y) / cell_size;
    int mid_row = (int)(enemy_y + Eheight/2) / cell_size;
    int bottom_row = (int)(enemy_y + Eheight - 1) / cell_size;
    int floor_row = (int)(enemy_y + Eheight) / cell_size;
    int left_col = (int)(offset_x) / cell_size;
    
    if (top_row < 0) top_row = 0;
    if (top_row >= 14) top_row = 13;
    if (mid_row < 0) mid_row = 0;
    if (mid_row >= 14) mid_row = 13;
    if (bottom_row < 0) bottom_row = 0;
    if (bottom_row >= 14) bottom_row = 13;
    if (floor_row < 0) floor_row = 0;
    if (floor_row >= 14) floor_row = 13;
    if (left_col < 0) left_col = 0;
    if (left_col >= 18) left_col = 17;
    
    char top_left = lvl[top_row][left_col];
    char left_mid = lvl[mid_row][left_col];
    char bottom_left = lvl[bottom_row][left_col];                       // enemy's occupying the coordinates 0-63 only with a height of 64 pixels so we subtract 1 to avoid looking at the next block/ floor 
                                                                                                                    //and to stay limited to the enemy's height
    //Check for Ledge at the bottom-left corner
    char floor_bottom_left=lvl[floor_row][left_col];
    bool is_floor_missing=(floor_bottom_left !='#' && floor_bottom_left !='-');

    if (top_left=='#' || left_mid=='#' || bottom_left=='#' || is_floor_missing){                //left collisions
    velocityX = -velocityX; 
    collision_detected = true;
    }
    }
if (!collision_detected){
enemy_x += velocityX;
}
}
void skeleton_horizontal_movement(char** lvl,const int cell_size,float& velocityX,int Eheight,int Ewidth,float& enemy_x,float& enemy_y)
{  float offset_x=enemy_x+velocityX;
    bool reverse=false;
    if(velocityX>0) {                     // Moving RIGHT
    //Predicted Cells to the right of the enemy
    // Bounds checking to prevent segmentation faults
    int top_row = (int)(enemy_y) / cell_size;
    int mid_row = (int)(enemy_y + Eheight/2) / cell_size;
    int bottom_row = (int)(enemy_y + Eheight - 1) / cell_size;
    int right_col = (int)(offset_x + Ewidth - 1) / cell_size;
    
    if (top_row < 0) top_row = 0;
    if (top_row >= 14) top_row = 13;
    if (mid_row < 0) mid_row = 0;
    if (mid_row >= 14) mid_row = 13;
    if (bottom_row < 0) bottom_row = 0;
    if (bottom_row >= 14) bottom_row = 13;
    if (right_col < 0) right_col = 0;
    if (right_col >= 18) right_col = 17;
    
    char top_right=lvl[top_row][right_col];
    char mid_right=lvl[mid_row][right_col];
    char bottom_right=lvl[bottom_row][right_col];
    
    // reverse direction upon hitting wall
    if(top_right=='#'||mid_right=='#' || bottom_right=='#'){
    reverse = true;
    }
        //No ledge detection: Skeletons walk off platforms
    }
    else if(velocityX<0){  // Moving left

       //Predicted Cells to the left of the enemy
    // Bounds checking to prevent segmentation faults
    int top_row = (int)(enemy_y) / cell_size;
    int mid_row = (int)(enemy_y + Eheight/2) / cell_size;
    int bottom_row = (int)(enemy_y + Eheight - 1) / cell_size;
    int left_col = (int)(offset_x) / cell_size;
    
    if (top_row < 0) top_row = 0;
    if (top_row >= 14) top_row = 13;
    if (mid_row < 0) mid_row = 0;
    if (mid_row >= 14) mid_row = 13;
    if (bottom_row < 0) bottom_row = 0;
    if (bottom_row >= 14) bottom_row = 13;
    if (left_col < 0) left_col = 0;
    if (left_col >= 18) left_col = 17;
    
    char top_left=lvl[top_row][left_col];
    char mid_left=lvl[mid_row][left_col];
    char bottom_left=lvl[bottom_row][left_col];

        if(top_left=='#' || mid_left=='#' || bottom_left=='#'){
        reverse = true;
        }
    }
 if(reverse){
    velocityX=-velocityX;
} 
else{
 enemy_x+=velocityX;
}
}



void skeleton_jump_decision(char** lvl,float& velocityX,float& velocityY,bool onGround,float skeleton_x,float skeleton_y,int cell_size, int height, int width,int& jump_cooldown)
{
    // Decrease cooldown timer
if(jump_cooldown>0) {                            //jump_cooldown is a timer that prevents abrupt jumping. this timer needs to go to zero before the skeleton can jump again.  
jump_cooldown--;                                // 1 sec= -60
return;
}

 if(!onGround)                // alr in air
 return;                       
 if(velocityY<0)              // alr moving up
 return;                    

   
 int skel_col=(int) skeleton_x/cell_size;                  
  int skel_row=(int) skeleton_y/cell_size;

 bool is_top_left_zone=(skel_col<5 && skel_row<6);                   // this zone is for the skeleton initialized at the top left platform; it needs a higher jump-strength to move to the top most platform of the game              
 if(is_top_left_zone){
 bool is_topPlat_visible = false;
                                                   // Look for the top platform (row 3, columns 5-11)
 if(velocityX>0)
 {
    // Check for platform at row 3 in the direction we're moving
    for(int check_x= skel_col+1;check_x<=11 && check_x<width;check_x++){        // to make sure it has a platform to its right, it starts searching from the col next to it till the right edge of the top platform. the width of the screen is just a safety check,
    // Bounds checking to prevent segmentation faults
    if(check_x >= 0 && check_x < width && (lvl[3][check_x]== '-'||lvl[3][check_x]=='#')){
            is_topPlat_visible=true;
            break;
    }
    }
    }
    if(is_topPlat_visible)
    { if(rand()%100<15){                               //rand() % 100: Picks a number between 0 and 99. < 15 means from 0 to 14.
        velocityY=-30.0f;                               // Stronger jump than normal
        velocityX=(velocityX > 0)? 4.5f:velocityX;    // Speed boost
        jump_cooldown = 180;                              // 180 frames / 60 frames per second = 3 seconds. 3seconds cooldown
        return;
    }
    }
    }
    else{
        // NORMAL SKELETONS: Standard ceiling checks,
        // dont jump at row 5 or above (close to ceiling)
    if(skel_row<=5)
    return; 
    if (skel_row - 3 < 1)                              // Need 3 blocks of clearance above
    return;                                         
    for(int i=1;i<=3;i++){                          // Check for ceiling obstruction in jump path
    if(skel_row - i<0)                                // skel is too close to ceiling
    return;
    // Bounds checking to prevent segmentation faults
    int check_row = skel_row - i;
    if(check_row < 0 || check_row >= 14 || skel_col < 0 || skel_col >= 18)
        return;
    if(lvl[check_row][skel_col]=='#' || lvl[check_row][skel_col]=='-'){                 // Ceiling in the way
      return;                                                                     
        }     
 }
}

    // check for platforms above
    bool platform_above=false;
    int platform_height=0;

    // Look 2-3 blocks above (or more for top-left zone)
    int max_jump_height=is_top_left_zone ? 4 : 3;     

 for(int dy=2;dy<=max_jump_height;dy++){        // dy= an int representing the no of blocks above the skel's head.It starts looking 2 blocks above the head. 1 is too close.
 int target_y = skel_row -dy;                      // target y is the targetted platform's row index

 // Normal skeletons: Platform must be at row 6 or below
 // Top-left skeletons: Can target any platform
 if(!is_top_left_zone && target_y<6) 
 continue;
 if(target_y<1 || target_y>=height) 
 continue;

 // Check adjacent columns
 for(int dx=-1;dx<=1;dx++){                       // checks 3 cols wrt the skelton's col. (-1 or up left col, 0 or directly above skel head col, +1 or up right col)
 int target_x=skel_col+dx;
 if(target_x<0 || target_x>=width) 
 continue;
// Bounds checking to prevent segmentation faults
 if(target_y < 0 || target_y >= 14 || target_x < 0 || target_x >= 18)
     continue;
// Is there a platform?
    bool has_platform=(lvl[target_y][target_x]=='#' || lvl[target_y][target_x]=='-');
// Is there space above it?
  bool has_landing_space=(target_y-1>=0) && (lvl[target_y-1][target_x]!='#' && lvl[target_y-1][target_x]!='-');
 if(has_platform && has_landing_space){
    platform_above = true;
 platform_height = dy;             // stores the iteration value of dy when platform is found
        break;
    }
}
  if(platform_above) 
  break;                // exit outer loop if platform found
}


 //Check for Gaps

 bool gap_ahead=false;
 int dir=(velocityX>0)? 1:-1;
 if(skel_col+dir>=0 && skel_col+dir<width && skel_row+1<height){
 // Bounds checking to prevent segmentation faults
 int check_row = skel_row + 1;
 int check_col1 = skel_col + dir;
 int check_col2 = skel_col + (dir * 2);
 if(check_row < 0 || check_row >= 14 || check_col1 < 0 || check_col1 >= 18) {
     // Out of bounds
 } else {
 // No floor ahead?
 bool no_floor=(lvl[check_row][check_col1]!='#' && lvl[check_row][check_col1]!='-');
  if(no_floor){
    // Landing spot 2 blocks ahead?
     if(check_col2>=0 && check_col2<width && check_row >= 0 && check_row < 14){
  bool landing_exists = (lvl[check_row][check_col2]=='#' || lvl[check_row][check_col2]=='-');
  if(landing_exists){
    gap_ahead=true;
    }}}}} 


    //Jump with appropriate strength
    //Standard jump strength for normal skeletons
	
 float jump_strength=-38.0f;

  //Jump to platforms 
  if(platform_above && platform_height<=max_jump_height){
 if(rand()%100<3){
    velocityY=jump_strength*0.7; //multiplied by 0.7 times to get a magnitude of jump strength tthat allows skeleton to jump to 1st platform and the T that i have in middle
     jump_cooldown=120+rand()%180;
    return;
    }
    }

    //Jump across gaps 
    if(gap_ahead){
        if(rand()%200<5){
    velocityY=jump_strength*0.5;
     jump_cooldown=90+rand()%180;
     return;
  }
    }

    //Random jump 
    if(rand()%500<2){
    velocityY=jump_strength; //jumps randomly with full strength toreach the top platform
    jump_cooldown=240+rand()%100;        
    return;
}
}

//////////////////////////////////////////////////////////////////////////////////////////////////
//level 2 chelnov

// Chelnov jump decision - follows player's vertical position
void chelnov_jump_decision(char** lvl, float& velocityX, float& velocityY, bool onGround, 
    float chelnov_x, float chelnov_y, float player_x, float player_y,
    int cell_size, int height, int width, int& jump_cooldown, int enemy_index = -1)
{
    // Cooldown check
    if (jump_cooldown > 0) {
        jump_cooldown--;
        return;
    }
    
    // Must be on ground and not already jumping
    if (!onGround || velocityY < 0)
        return;
    
    // Get grid positions (scan entire screen for player)
    int chelnov_row = (int)(chelnov_y / cell_size);
    int chelnov_col = (int)(chelnov_x / cell_size);
    int player_row = (int)(player_y / cell_size);
    
    // Bounds check
    if (chelnov_row < 0 || chelnov_row >= height || chelnov_col < 0 || chelnov_col >= width)
        return;
    
    // Calculate vertical relationship (entire screen range)
    int row_difference = player_row - chelnov_row;
    
    if (row_difference == 0)
        return;  // Same row - no vertical action needed
    
    // SPECIAL CASE: Chelnov on top platforms (rows 1-5)
    if (chelnov_row <= 5) {
        // If player is below, aggressively try to fall down to reach them
        if (row_difference > 0) {
            // Try dropping through platforms
            if (chelnov_row + 1 < height) {
                int check_row = chelnov_row + 1;
                if (check_row >= 0 && check_row < 14 && chelnov_col >= 0 && chelnov_col < 18) {
                    char platform_below = lvl[check_row][chelnov_col];
                    if (platform_below == '-' && rand() % 100 < 80) {  // 80% chanceance
                        velocityY = 5.0f;  // Push down to fall through
                        jump_cooldown = 20;
                        return;
                    }
                }
            }
            
            // Check for gaps in BOTH directions to maximize falling opportunities
            int move_dir = (velocityX > 0) ? 1 : -1;
            int check_col = chelnov_col + move_dir;
            
            // First check movement direction
            if (check_col >= 0 && check_col < width && chelnov_row + 1 < height) {
                // Bounds checking to prevent segmentation faults
                int check_row = chelnov_row + 1;
                if(check_row >= 0 && check_row < 14 && check_col >= 0 && check_col < 18) {
                    char floor_ahead = lvl[check_row][check_col];
                    bool is_gap = (floor_ahead != '#' && floor_ahead != '-' && 
                                  floor_ahead != 'U' && floor_ahead != 'D');
                    
                    if (is_gap && rand() % 100 < 80) {  // 80% chance
                        // Just keep walking forward - no jump needed, let gravity take over
                        jump_cooldown = 20;
                        return;
                    }
                }
            }
            
            // Also check opposite direction
            int opposite_col = chelnov_col - move_dir;
            if (opposite_col >= 0 && opposite_col < width && chelnov_row + 1 < height) {
                // Bounds checking to prevent segmentation faults
                int check_row = chelnov_row + 1;
                if(check_row >= 0 && check_row < 14 && opposite_col >= 0 && opposite_col < 18) {
                    char floor_behind = lvl[check_row][opposite_col];
                    bool is_gap_behind = (floor_behind != '#' && floor_behind != '-' && 
                                         floor_behind != 'U' && floor_behind != 'D');
                    
                    if (is_gap_behind && rand() % 100 < 60) {  // 60% chance to reverse direction
                        velocityX = -velocityX;  // Reverse direction to walk off the other edge
                        jump_cooldown = 20;
                        return;
                    }
                }
            }
        }
        // If player is above: DO NOT JUMP - just continue horizontal motion
        // The ledge detection in horizontal motion will handle direction changes
        return;
    }
    
    // PLAYER IS ABOVE (row_difference < 0) - Chelnov on rows 6+
    if (row_difference < 0) {
        // Check ceiling clearance (need 3 blocks above)
        if (chelnov_row - 3 < 1)
            return;
        
        for (int i = 1; i <= 3; i++) {
            // Bounds checking to prevent segmentation faults
            int check_row = chelnov_row - i;
            if(check_row < 0 || check_row >= 14 || chelnov_col < 0 || chelnov_col >= 18)
                return;
            char tile_above = lvl[check_row][chelnov_col];
            if (tile_above == '#' || tile_above == '-')
                return;  // Ceiling blocks jump path
        }
        
        // Search for platform above (aggressive search up to 10 blocks)
        bool platform_found = false;
        
        for (int dy = 2; dy <= 10; dy++) {
            int target_row = chelnov_row - dy;
            
            if (target_row < 1 || target_row >= height)
                continue;
            
            // Check adjacent columns for platform
            for (int dx = -1; dx <= 1; dx++) {
                int target_col = chelnov_col + dx;
                
                if (target_col < 0 || target_col >= width)
                    continue;
                
                // Bounds checking to prevent segmentation faults
                if(target_row < 0 || target_row >= 14 || target_col < 0 || target_col >= 18)
                    continue;
                
                char tile = lvl[target_row][target_col];
                bool is_platform = (tile == '#' || tile == '-' || tile == 'U' || tile == 'D');
                
                if (!is_platform)
                    continue;
                
                // Check landing space
                char tile_above = (target_row - 1 >= 0) ? lvl[target_row - 1][target_col] : ' ';
                bool has_space = (tile_above != '#' && tile_above != '-' && 
                                 tile_above != 'U' && tile_above != 'D');
                
                if (has_space) {
                    platform_found = true;
                    break;
                }
            }
            
            if (platform_found)
                break;
        }
        
        // Jump to platform above
        if (platform_found && rand() % 100 < 85) {  // 85% chance - very aggressive
            velocityY = -35.0f;
            jump_cooldown = 30 + rand() % 60;
        }
        
        return;
    }
    
    // PLAYER IS BELOW (row_difference > 0) - Chelnov on rows 6+
    // Aggressively drop down to reach player
    
    // Try dropping through one-way platforms
    if (chelnov_row + 1 < height) {
        // Bounds checking to prevent segmentation faults
        int check_row = chelnov_row + 1;
        if(check_row >= 0 && check_row < 14 && chelnov_col >= 0 && chelnov_col < 18) {
            char platform_below = lvl[check_row][chelnov_col];
            
            if (platform_below == '-' && rand() % 100 < 70) {  // 70% chance
                velocityY = 5.0f;
                jump_cooldown = 30;
                return;
            }
        }
    }
    
    // Try walking off ledges
    int move_dir = (velocityX > 0) ? 1 : -1;
    int check_col = chelnov_col + move_dir;
    
    if (check_col >= 0 && check_col < width && chelnov_row + 1 < height) {
        // Bounds checking to prevent segmentation faults
        int check_row = chelnov_row + 1;
        if(check_row >= 0 && check_row < 14 && check_col >= 0 && check_col < 18) {
            char floor_ahead = lvl[check_row][check_col];
            bool is_gap = (floor_ahead != '#' && floor_ahead != '-' && 
                          floor_ahead != 'U' && floor_ahead != 'D');
            
            if (is_gap && rand() % 100 < 70) {  // 70% chance
                velocityY = -8.0f;  // Small hop to clear edge and fall
                jump_cooldown = 30;
                return;
            }
        }
    }
}
// Chelnov Fire Ball Functions
void chelnov_shoot_fireball(float chelnov_x, float chelnov_y, float player_x, 
    float fireball_X[], float fireball_Y[], float fireball_SpeedX[], bool fireball_Active[], int MAX_FIREBALLS) {
    
    // Find first inactive fireball slot
    for (int i = 0; i < MAX_FIREBALLS; i++) {
        if (!fireball_Active[i]) {
            // Position fireball at Chelnov's center
            fireball_X[i] = chelnov_x + 32; 
            fireball_Y[i] = chelnov_y + 32;
            
            // Determine direction based on player position
            if (player_x < chelnov_x) {
                fireball_SpeedX[i] = -8.0f; // Shoot left
            } else {
                fireball_SpeedX[i] = 8.0f; // Shoot right
            }
            
            fireball_Active[i] = true;
            break; // Only shoot one fireball
        }
    }
}

void update_fireballs(float fireball_X[], float fireball_Y[], float fireball_SpeedX[], 
    bool fireball_Active[], int MAX_FIREBALLS, int screen_width) {
    
    for (int i = 0; i < MAX_FIREBALLS; i++) {
        if (fireball_Active[i]) {
            // Move fireball horizontally
            fireball_X[i] += fireball_SpeedX[i];
            
            // Deactivate if off screen
            if (fireball_X[i] < 0 || fireball_X[i] > screen_width) {
                fireball_Active[i] = false;
            }
        }
    }
}
/////////////////////////////////////////////////////////////////////////////////////////////////////


//Collision
bool CheckCollision(float player_x, float player_y, float PlayerHeight, float PlayerWidth, float ghost_x, float ghost_y, float GhostWidth, 
	float GhostHeight){

		//collisions checks which involve the actual collision and not the predicted offset must use not offset x or y

		float player_right = player_x + PlayerWidth;
		float player_left = player_x;
		float player_top = player_y;
		float player_bottom = player_y + PlayerHeight;

		float ghost_right = ghost_x + GhostWidth;
		float ghost_left= ghost_x;
		float ghost_top = ghost_y;
		float ghost_bottom = ghost_y + GhostHeight;

	if ((player_right>ghost_left)&&(player_left<ghost_right)&&(player_bottom>ghost_top)&&
	(player_top<ghost_bottom)){
		return true; //collision detected
	}

	return false;
}

//Vaccum Capture
bool detectedByVacuum(float vaccumrange, float player_x, float player_y, float PHeight, float Pwidth, 
	float enemy_y, float enemy_x, float EnemyH, float EnemyW){
	//if it's within vacuum's range, return true
	// float player_mid_y = player_y+ PHeight/2.0f;
	// float player_right_x = player_x + Pwidth;
	// float enemy_mid_y = enemy_y + EnemyH/2.0f;
	// float enemy_right_x = enemy_x + EnemyW;

	float d_X = enemy_x - player_x; 
	float d_Y = enemy_y - player_y;

	float d_resultant_squared = d_X*d_X + d_Y*d_Y; //the distance formulas should for all positions because eventually square is taken

	if (d_resultant_squared <= vaccumrange*vaccumrange){ 
		//d_resultant is in a squared form to avoid taking sqroot; that is why vaccum range has also been squared
		// using the fact that if 12 < 13, then 12*12 < 13*13;

		return true;
	}

	return false;
}

bool inVaccumDirection(bool VaccumUp, bool VaccumDown, bool VaccumRight, bool VaccumLeft,
	float player_x, float player_y, float enemy_x, float enemy_y, float width_factor){

		//trying to implement a cone type range for the vaccum in each of the four directions

	float d_X = enemy_x - player_x; 
	float d_Y = enemy_y - player_y;

	float abs_dX = (d_X < 0)? -d_X: d_X;
	float abs_dY = (d_Y < 0)? -d_Y: d_Y; 
	
	//im increasing the suction angle by allowing more range to the secondary axis of each direction

	if (VaccumUp){

		if (player_y >= enemy_y){//if the enemy is above the player
			if (abs_dX < abs_dY*width_factor){//when the vacuum is facing up, i can increase the suction angle by widening it horizontally; i did that by allowing
				// a greater value of dX inside the check
				return true;
			}
		}
		return false;
	}

	else if (VaccumDown){
		if (player_y <= enemy_y){
			if (abs_dX < abs_dY*width_factor){
	//when the vacuum is facing down,same logic 
				return true;
			}
		}
		return false;
	}

	else if (VaccumLeft){
		if (enemy_x < player_x){
			if (abs_dX*width_factor > abs_dY){//when vaccum is towards left, i need to increase its dY range so that its suction radius may increase vertically
			return true;
			}
		}
		return false;
	}

	else if (VaccumRight){
		if (enemy_x > player_x){
			if (abs_dX*width_factor > abs_dY*width_factor){//same logic
				return true;
			}
		}
		return false;
	}
	return false;
}

//Shooting Functions

void shootSingleEnemy(int& captured_count, int capturedEnemies[], float projectileVelocityX[], 
	float projectileVelocityY[], bool isProjectile[], int ProjectileState[], int eState[], float eX[], float eY[], float player_x, float player_y, 
	float PlayerWidth, float PlayerHeight, bool lastUp, bool lastDown, bool lastLeft, bool lastRight ){
	

	if (captured_count <= 0) return;
	

	int enemyindex = capturedEnemies[captured_count -1];
	capturedEnemies[captured_count-1] = -1; //clearing the slot
	captured_count--;//for next game loop and net time single shot key is pressed


	float launchX = player_x + PlayerWidth/2; 
	float launchY = player_y + PlayerHeight/2;

	eX[enemyindex] = launchX;
	eY[enemyindex] = launchY;

	isProjectile[enemyindex] = true;
	ProjectileState[enemyindex] = 0; 
	// ProjectilelifeTimer[enemyindex] = 0;

	if (lastUp){
		projectileVelocityX[enemyindex] = 0;
		projectileVelocityY[enemyindex] = -28.0f;
	}

	else if (lastDown){
		projectileVelocityX[enemyindex] = 0;
		projectileVelocityY[enemyindex] = 28.0f;
	}

	else if (lastLeft){
		projectileVelocityX[enemyindex] = -18.0f;
		projectileVelocityY[enemyindex] = 0;
	}

	else if (lastRight){
		projectileVelocityX[enemyindex] = 18.0f;
		projectileVelocityY[enemyindex] = 0;
	}

	else{
		//default direction

	}

	eState[enemyindex] = 1; //enemy is again alive but now as projectile

}

void shootMultipleEnemies(int& captured_count, int capturedEnemies[], float projectileVelocityX[], 
	float projectileVelocityY[], bool isProjectile[], int ProjectileState[], int eState[], float eX[], float eY[], float player_x, float player_y, 
	float PlayerWidth, float PlayerHeight, bool lastUp, bool lastDown, bool lastLeft, bool lastRight ){

	while(captured_count>0){
		shootSingleEnemy( captured_count,  capturedEnemies,  projectileVelocityX, 
	 projectileVelocityY, isProjectile, ProjectileState,  eState, eX,  eY,  player_x,  player_y, 
	 PlayerWidth,  PlayerHeight,  lastUp, lastDown,  lastLeft,  lastRight );}
}

//powerups
void PowerUpsSpawner(float x, float y, float pX[], float pY[], int pType[], bool pActive[], int max_powerups){
		for (int i = 0; i<max_powerups; i++){
			if (!pActive[i]){//empty slot meaning this index doesnt have a power up right now
				pActive[i] = true;
				pX[i] = x;
				pY[i] = y;
				pType[i] = rand()%4; //0 for speed, 1 is range, 2 is power, 3 is for lifecount
				break;
			}
		}

	}

void PowerupGravity(char** lvl, float pX[], float pY[], bool pActive[], int max_powerups,
int cell_size, int screen_height_cells, int screen_width_cells){
    for (int i = 0; i<max_powerups; i++){
        if (pActive[i]){
            int p_row = (int)(pY[i]+64)/cell_size; //64 is the power up height
            int p_col = (int)(pX[i] + 32)/cell_size; //32 is the center of the power up sprite

            // Bounds checking to prevent segmentation faults
            if (p_row >= 0 && p_row <screen_height_cells && p_col <screen_width_cells && p_col >= 0){
                char blockBelow = lvl[p_row][p_col];

                if (blockBelow != '#' && blockBelow != '-'){
                    pY[i] = pY[i] + 3.0f;
                }
                else{
                    pY[i] = (p_row*cell_size) - 64; //to snap to the platform
                }
            }
        }
    }
}

void VacuumdetectPowerup(float player_x, float player_y, float pX[], float pY[], bool pActive[], int max_powerups, float
vacuum_range, bool Up, bool Down, bool Right, bool Left, bool isPulling, float arc_factor ){

	if (!isPulling) return;

	for (int i = 0; i<max_powerups; i++){
		float d_X = pX[i] - player_x;
		float d_Y = pY[i] - player_y;
		float dist = sqrt(d_X*d_X + d_Y*d_Y);

		if (dist<vacuum_range){
			float abs_dX = abs(d_X); float abs_dY = abs(d_Y);
			bool inDirection = false;
			
			if (Up&& player_y >= pY[i]){
				inDirection =( abs_dX < abs_dY/arc_factor);}

			else if (Down && player_y <= pY[i]){
				inDirection = (abs_dX < abs_dY/arc_factor);}

			else if (Left && pX[i]< player_x){
				inDirection = (abs_dY < abs_dX/arc_factor);}

			else if (Right && pX[i]>player_x){
				inDirection = (abs_dY < abs_dX/arc_factor);
			}
		if (inDirection){
			float speed = 6.0f;
			pX[i] = pX[i] - (d_X/dist)*speed; pY[i] = pY[i] - (d_Y/dist)*speed;
			
		}
		
		}
	}

	}

void applyPowerUp(int powerupType, float& player_speed, float & vacuum_range, 
float& vacuum_width, int& player_lives ){
    if (powerupType == 0){
        player_speed = player_speed*2.0f;
    }

    else if (powerupType ==1){
        vacuum_width = vacuum_width * 1.5f;
    }

    else if (powerupType == 2){
        vacuum_range = vacuum_range * 1.8f;
    }
    else if (powerupType == 3){
        player_lives++;
    }
}


//projectile

void movementofProjectile(char **lvl, int enemyIndex, float eX[], float
eY[], int eWidth[], int eHeight[], bool isProjectile[], float projectileVx[],
float ProjectileVy[], int ProjectileState[], const int cellsize, const float gravity, 
int screen_width_cells, int screen_height_cells, int projectilelifetimer[], int eState[], int eType[], 
float pX[], float pY[], int pType[], bool pActive[], int max_powerups ){

	int max_Lifetime;

	if (eType[enemyIndex]==0){
		max_Lifetime = 120;
	}
	else if (eType[enemyIndex]==1){
		max_Lifetime = 180;
	}
	else{
		//fill later for chelnov and invisible man 
	}


	if (!isProjectile[enemyIndex]) return;//if at that iteration, the enemy index is of an enemy that isnt a projectile so return 

	projectilelifetimer[enemyIndex]++; //timer for the lifetime of that projectile

	if (projectilelifetimer[enemyIndex]>max_Lifetime){ //after max time of hit enemy secs the projectile vanishes on its on
		isProjectile[enemyIndex] = false; //no longer a projectile

		//spawing a power up before the projectile is set to dead and displaced from the screen
		PowerUpsSpawner(eX[enemyIndex], eY[enemyIndex], pX, pY, pType, pActive, max_powerups);

		eState[enemyIndex] = 0; //enemy is dead
		eX[enemyIndex] = -1000; eY[enemyIndex] = -1000; //removed from screen
		projectilelifetimer[enemyIndex] = 0; // that enemy's lifetime = 0
		return;
	}

	if (ProjectileState[enemyIndex]== 0){
		//if in a state of flying

		ProjectileVy[enemyIndex] += gravity*0.8f;

		float next_x = eX[enemyIndex] + projectileVx[enemyIndex];
		float next_y = eY[enemyIndex] + ProjectileVy[enemyIndex];

		//horizontal collisions
		//right

		if (projectileVx[enemyIndex]>0){
			// Bounds checking to prevent segmentation faults
			int top_row = (int)(eY[enemyIndex]) / cellsize;
			int mid_row = (int)(eY[enemyIndex] + ((eHeight[enemyIndex]-1)/2)) / cellsize;
			int bottom_row = (int)(eY[enemyIndex] + eHeight[enemyIndex]-1) / cellsize;
			int right_col = (int)(next_x + eWidth[enemyIndex]-1) / cellsize;

			if (top_row < 0) top_row = 0;
			if (top_row >= 14) top_row = 13;
			if (mid_row < 0) mid_row = 0;
			if (mid_row >= 14) mid_row = 13;
			if (bottom_row < 0) bottom_row = 0;
			if (bottom_row >= 14) bottom_row = 13;
			if (right_col < 0) right_col = 0;
			if (right_col >= 18) right_col = 17;

			char top_right = lvl[top_row][right_col];
			char mid_right = lvl[mid_row][right_col];
			char bottom_right = lvl[bottom_row][right_col];

			
			if (top_right =='#' || mid_right == '#' || bottom_right == '#'){//if the projectile is about to collide with a wall
				projectileVx[enemyIndex] = -projectileVx[enemyIndex];
				ProjectileVy[enemyIndex] = -ProjectileVy[enemyIndex];//reversing its horizontal velocity
				next_x = eX[enemyIndex]; //no horizontal movement for this frame
			}
		}

	else if (projectileVx[enemyIndex]<0){
			// Bounds checking to prevent segmentation faults
			int top_row = (int)(eY[enemyIndex]) / cellsize;
			int mid_row = (int)(eY[enemyIndex] + ((eHeight[enemyIndex]-1)/2)) / cellsize;
			int bottom_row = (int)(eY[enemyIndex] + eHeight[enemyIndex]-1) / cellsize;
			int left_col = (int)(next_x) / cellsize;

			if (top_row < 0) top_row = 0;
			if (top_row >= 14) top_row = 13;
			if (mid_row < 0) mid_row = 0;
			if (mid_row >= 14) mid_row = 13;
			if (bottom_row < 0) bottom_row = 0;
			if (bottom_row >= 14) bottom_row = 13;
			if (left_col < 0) left_col = 0;
			if (left_col >= 18) left_col = 17;

			char top_left = lvl[top_row][left_col];
			char mid_left = lvl[mid_row][left_col];
			char bottom_left = lvl[bottom_row][left_col];

			
			if (top_left =='#' || mid_left == '#' || bottom_left == '#'){//if the projectile is about to collide with a wall
				projectileVx[enemyIndex] = -projectileVx[enemyIndex];
				ProjectileVy[enemyIndex] = -ProjectileVy[enemyIndex];//reversing its horizontal velocity
				next_x = eX[enemyIndex];
			}
	}

		if (ProjectileVy[enemyIndex] > 0){
			//falling
			// Bounds checking to prevent segmentation faults
			int bottom_row = (int)(next_y + eHeight[enemyIndex]-1) / cellsize;
			int left_col = (int)(next_x) / cellsize;
			int right_col = (int)(next_x + eWidth[enemyIndex]-1) / cellsize;
			int mid_col = (int)(next_x + (eWidth[enemyIndex]/2)) / cellsize;

			if (bottom_row < 0) bottom_row = 0;
			if (bottom_row >= 14) bottom_row = 13;
			if (left_col < 0) left_col = 0;
			if (left_col >= 18) left_col = 17;
			if (right_col < 0) right_col = 0;
			if (right_col >= 18) right_col = 17;
			if (mid_col < 0) mid_col = 0;
			if (mid_col >= 18) mid_col = 17;

			char bottom_left = lvl[bottom_row][left_col];
			char bottom_right = lvl[bottom_row][right_col];
			char bottom_mid = lvl[bottom_row][mid_col];
			
			if (bottom_left == '#' || bottom_right == '#' || bottom_mid == '#'){
				ProjectileState[enemyIndex] = 1; //changing state to rolling

				
			//adjusting the projectile ball to the top of the platform

			int platformRow = (int)(next_y + eHeight[enemyIndex]-1) / cellsize;
			eY[enemyIndex] = platformRow * cellsize - eHeight[enemyIndex];

			//if the projectile hd been shot up initially, then im giving it a random horizontal speed now
			if (projectileVx[enemyIndex] == 0){
				projectileVx[enemyIndex]= (rand()%3 == 0)? 8.0f: -8.0f;

			}
			else{
				projectileVx[enemyIndex] = (projectileVx[enemyIndex]>0)? 8.0f: -8.0f;
			}

			ProjectileVy[enemyIndex] = 0; //now it wont move vertically because it has collided with ground
			next_y = eY[enemyIndex];

			}

			else if (bottom_left == '-' || bottom_right == '-' || bottom_mid == '-'){ //if thre's a predicted platform below
				int platformRow = (int)(next_y + eHeight[enemyIndex]-1)/cellsize;
				float platformTop = platformRow*cellsize;

				if (eY[enemyIndex]+ eHeight[enemyIndex]<=platformTop +10){ //if the projectile is falling on a platform from above
					eY[enemyIndex] = platformRow*cellsize - eHeight[enemyIndex]; //aligning proj to top of the platform
					ProjectileState[enemyIndex] = 1; //falling

				if (projectileVx[enemyIndex] == 0){
					projectileVx[enemyIndex] = (rand()%2 == 0)? 8.0f:-8.0f;
				}

				else{
					projectileVx[enemyIndex] = (projectileVx[enemyIndex]>0)? 8.0f:-8.0f;
				}

				ProjectileVy[enemyIndex] = 0;
				next_y = eY[enemyIndex];
				}
			}

		}

		else if (ProjectileVy[enemyIndex] < 0){//upwards
			// Bounds checking to prevent segmentation faults
			int top_row = (int)(next_y) / cellsize;
			int left_col = (int)(next_x) / cellsize;
			int right_col = (int)(next_x + eWidth[enemyIndex]-1) / cellsize;
			int mid_col = (int)(next_x + (eWidth[enemyIndex]/2)) / cellsize;

			if (top_row < 0) top_row = 0;
			if (top_row >= 14) top_row = 13;
			if (left_col < 0) left_col = 0;
			if (left_col >= 18) left_col = 17;
			if (right_col < 0) right_col = 0;
			if (right_col >= 18) right_col = 17;
			if (mid_col < 0) mid_col = 0;
			if (mid_col >= 18) mid_col = 17;

			char top_left = lvl[top_row][left_col];
			char top_right = lvl[top_row][right_col];
			char top_mid = lvl[top_row][mid_col];

			if (top_left =='#' || top_right == '#' || top_mid == '#'){//if the projectile is about to collide with a ceiling
				ProjectileVy[enemyIndex] = -ProjectileVy[enemyIndex] * 0.4f; //it bounces down but with less velocity
				next_y = eY[enemyIndex]; //no  movement for this frame
			}

		}

		// - walay platforms will allow pass through so not checking them

			eX[enemyIndex] = next_x;
			eY[enemyIndex] = next_y;

}
 
	else if (ProjectileState[enemyIndex] == 1){ //if the projectile was already rolling

		float next_x = eX[enemyIndex] + projectileVx[enemyIndex];

		//checking if the projectile is about to fall or not'

		int Row = (int)(eY[enemyIndex] + eHeight[enemyIndex])/cellsize; //at bottom of projectile and center in width
		int Col = (int)(next_x + eWidth[enemyIndex]/2)/cellsize;

		if (Row<screen_height_cells && Col >=0 && Col< screen_width_cells){
			char next_floor = lvl[Row][Col];

			if (next_floor != '#' && next_floor != '-' ){
				ProjectileState[enemyIndex] = 0; //falling state
				ProjectileVy[enemyIndex] = 0; //start falling with v = 0 intially
				eX[enemyIndex] = next_x;
				return;
			}
		}

		//when its rolling and about to collide horizontally

		if (projectileVx[enemyIndex]<0){
			// Bounds checking to prevent segmentation faults
			int top_row = (int)(eY[enemyIndex]) / cellsize;
			int mid_row = (int)(eY[enemyIndex] + (eHeight[enemyIndex]/2)) / cellsize;
			int left_col = (int)(next_x) / cellsize;

			if (top_row < 0) top_row = 0;
			if (top_row >= 14) top_row = 13;
			if (mid_row < 0) mid_row = 0;
			if (mid_row >= 14) mid_row = 13;
			if (left_col < 0) left_col = 0;
			if (left_col >= 18) left_col = 17;

			char top_left = lvl[top_row][left_col];
			char mid_left = lvl[mid_row][left_col];

			if (top_left == '#' || mid_left == '#'){
				projectileVx[enemyIndex] = -projectileVx[enemyIndex];
				ProjectileVy[enemyIndex] = -ProjectileVy[enemyIndex];
				next_x = eX[enemyIndex];
			}

		}

		else if (projectileVx[enemyIndex]>0){
			// Bounds checking to prevent segmentation faults
			int top_row = (int)(eY[enemyIndex]) / cellsize;
			int mid_row = (int)(eY[enemyIndex] + (eHeight[enemyIndex]/2)) / cellsize;
			int right_col = (int)(next_x + eWidth[enemyIndex]-1) / cellsize;

			if (top_row < 0) top_row = 0;
			if (top_row >= 14) top_row = 13;
			if (mid_row < 0) mid_row = 0;
			if (mid_row >= 14) mid_row = 13;
			if (right_col < 0) right_col = 0;
			if (right_col >= 18) right_col = 17;

			char top_right = lvl[top_row][right_col];
			char mid_right = lvl[mid_row][right_col];

			if (top_right == '#' || mid_right == '#'){
				projectileVx[enemyIndex] = -projectileVx[enemyIndex];
				ProjectileVy[enemyIndex] = -ProjectileVy[enemyIndex];
				next_x = eX[enemyIndex];
			}

		}

		eX[enemyIndex] = next_x;
	}

}

void checkingProjectileEnemyCollision(int ProjectileIndex, float ProjectileVx[], float ProjectileVy[], bool
isProjectile[], int ProjectileState[], int ProjectilelifeTimer[], int eState[], int eType[], float eX[], float eY[], int eWidth[], 
int eHeight[], int& player_score, int& combo, int maxEnemies){

	if (!isProjectile[ProjectileIndex]) return;
	if(eState[ProjectileIndex] == 0 || eState[ProjectileIndex] == 4) return;

	float projX = eX[ProjectileIndex];
	float projY = eY[ProjectileIndex];
	float projWidth = eWidth[ProjectileIndex];
	float projHeight = eHeight[ProjectileIndex];

	for (int i = 0; i<maxEnemies; i++){

		if (i == ProjectileIndex) continue; //the same enemy is in projectile so no need to check that

		if (eState[i] == 0 || eState[i] == 4 || isProjectile[i]) continue; //dead or captured or projectile enemies arent required for collision checks
		if (eState[i] == 2 || eState[i] == 3) continue;//so do stunned and being pulled ones

		float enemX = eX[i];
		float enemY = eY[i];
		float enemWidth = eWidth[i];
		float enemHeight = eHeight[i];

		if (
			projX < enemX + enemWidth 
			&&
			projX + projWidth > enemX
			&&
			projY < enemY+ enemHeight
			&&
			projY + projHeight > enemY
		){
			//at collision, the ith enemy which underwent collision hum usy projectile bana rhy hein for a while
			isProjectile[i] = true;
			ProjectileState[i] = 0;
			ProjectilelifeTimer[i] = 0;
			ProjectileVx[i]  =(eX[i]>eX[ProjectileIndex])?8.0f: -8.0f;
			ProjectileVy[i] = -20.0f;

			eState[i] = 1; //enemy is still alive tho as a projectile
            ProjectileDefeatPoints(player_score, eType[i], combo, 1); //1 consecutive kill right now

			// eState[i] = 0; //that enemy is dead
			// eX[i] = -1000; eY[i] = -1000; //removing it from the screen
			// eState[ProjectileIndex] = 0;
			// isProjectile[ProjectileIndex] = false;
			// eX[ProjectileIndex] = -1000; eY[ProjectileIndex] = -1000;
			
		break;

	}

	}
}

//to cycle through the sprite sheets frame by frame, i created this function
// frame timer is used for each frame; when a frame reaches framespeed, its timer is reset and we move onto next frame

void PlayerAnimation(float player_x, float player_y, int velocityY, int &animationTimer, int& animationFrame, int framespeed, 
Sprite& sprite, bool onGround, bool& facingRight, bool movingleft, bool movingRight, int Player_Height, int Player_Width, 
bool vacuumActive, bool crouching, bool isDead){

	// animationTimer++; //i will call this function in game loop so need to increment timer every frame

	int ColOfmaxFrame= 0; 
	int row = 0;

	if (isDead){
		row = 4;
		ColOfmaxFrame = 5;
		animationTimer++;

		if (animationTimer >= 15){
			animationTimer = 0;
			if (animationFrame < ColOfmaxFrame) animationFrame++;
		}

		sprite.setTextureRect(IntRect(animationFrame*64, row*64, 64, 64));
		sprite.setScale(2.0f, 2.0f);
		sprite.setPosition(player_x - 32, player_y -64);
		return; //exiting because the player has died
	}

	if (vacuumActive){
		row = 5;
		ColOfmaxFrame = 0;//vacuum has just one frame
		animationTimer++;

	}

	else if (crouching && onGround){
		row = 3;
		ColOfmaxFrame = 0; //one frame for couching
		animationTimer++;
	}


	else if (velocityY !=0){
		row = 2; //jumping row in sprite sheet
		ColOfmaxFrame = 4;
		animationTimer++;
	}

	else if (movingleft || movingRight){
		row = 1;
		ColOfmaxFrame = 3;
		animationTimer++;
	}
	else{
		row = 0;
		ColOfmaxFrame = 0;
		animationFrame = 0; //the idle frame has to be set to zero each time
		animationTimer = 0;
		// sprite.setTextureRect(IntRect(animationFrame*64, row*64, 64, 64));
		// sprite.setPosition(player_x, player_y);
		// return;
	}
	
	//updating the frame when timer reaches speed
	if (animationTimer >= framespeed){
		animationTimer = 0;
		animationFrame++; //when the time of frame has ended, we move to the next frame
		if (animationFrame > ColOfmaxFrame) animationFrame = 0;
	}

	//setting texture's rectangle
	sprite.setTextureRect(IntRect(animationFrame*64, row*64, 64, 64));

	//for facing direction
	if (movingleft){
		facingRight = false;
	}

	else if (movingRight){
		facingRight = true;
		}
	
	if ( facingRight){
		sprite.setScale(-2.0f, 2.0f);//to flip the same frame horizontally to accomodate right movement

		//calculation for the right offset:
		/*
			by doing -2 scaling on x, the top left of sprite's bounding box went to 2*64 to the right if it was initially at 0
			so to make it come to the center 
			for flipped player_x + 64 which is collision width + 32 for centering = player_x + 96
			adding 32 from one side makes the bounding box come in the middle of the sprite rectangle horizontally
			adding -60 just to make the sprite box's feet aligned with the feet of the bouding box of the player
		*/
		sprite.setPosition(player_x+128, player_y-60); //player was 64pixels in width and height; when scaled 2x, the player_x top left went to -64
			}

			else{//if idle player is not facing left, need to flip it to make the sprite face otherway round
				sprite.setScale(2.0f, 2.0f);
				//to center 128px sprite over 64px collision, 128-64 = 64 extra pixels
				//shifting to left by 32 to make it to center
				sprite.setPosition(player_x-32, player_y-60);
			}
	}



void EnemAnimation(int enemyIndex, int eType[], int eState[], 
	float eSpeed[], float eX[], float eY[], int eAnimFrame[], int eAnimTimer[],

	 int ghostframespeed, int skeletonFramespeed, bool isProjectile[], Sprite eSprite[], bool eOnGround[], int eWidht[], int eHeight[], const float Enemy_Scale ){


		const float Offset = 64.0f * Enemy_Scale;

	if ((eState[enemyIndex] == 0)|| (eState[enemyIndex] == 4)) return; // not animating dead and captured enemies
	
	eAnimTimer[enemyIndex]++;

		Sprite& sprite = eSprite[enemyIndex];//each individial enemy sprite
		
		if (eType[enemyIndex] == 0){//if the enemy is ghost

			if (eAnimTimer[enemyIndex] >= ghostframespeed){
				eAnimTimer[enemyIndex] = 0;
				eAnimFrame[enemyIndex]++;
			}

			if (isProjectile[enemyIndex]){ //row index 4 and total 6 frames for projectile

				if (eAnimFrame[enemyIndex] >= 6) eAnimFrame[enemyIndex] = 0;
				
				sprite.setTextureRect(IntRect(eAnimFrame[enemyIndex]*64, 4*64, 64, 64));
			}

			else if (eState[enemyIndex]==2){ //if the ghost was stunned
				//row 2 and 3 frames
				if (eAnimFrame[enemyIndex] >=3) eAnimFrame[enemyIndex] = 0;
				sprite.setTextureRect(IntRect(eAnimFrame[enemyIndex]*64, 2*64, 64, 64));

			}

			else if (eState[enemyIndex] == 3){//if the ghost is pulled
				
				//row 3 and 5 frames
				if (eAnimFrame[enemyIndex] >=5) eAnimFrame[enemyIndex] = 0;
				sprite.setTextureRect(IntRect(eAnimFrame[enemyIndex]*64, 3*64, 64, 64));
			}

			else{ //walking ghost
				
				if (eAnimFrame[enemyIndex] >= 3) eAnimFrame[enemyIndex] = 0;

				// int row = 1 + (eAnimFrame[enemyIndex] / 3); //row 1 or 2
				// int col = eAnimFrame[enemyIndex] % 3; //cols 0, 1, 2; at third, move to 0 again

				sprite.setTextureRect(IntRect(eAnimFrame[enemyIndex]*64, 1*64, 64, 64));
			}

			if(eSpeed[enemyIndex]<0){//ghost moving to the left
				sprite.setScale(Enemy_Scale, Enemy_Scale);
				sprite.setPosition(eX[enemyIndex]-32, eY[enemyIndex]-64);
			}
			else{ //ghost is moving to the right
				sprite.setScale(-Enemy_Scale, Enemy_Scale);
				sprite.setPosition(eX[enemyIndex]+ 64+32, eY[enemyIndex]-64);
			}
		}

		else if (eType[enemyIndex] == 1){ //for skeleton

			if (eAnimTimer[enemyIndex] >= skeletonFramespeed){
				eAnimTimer[enemyIndex] = 0;
				eAnimFrame[enemyIndex]++;
			}
			if (isProjectile[enemyIndex]){
				
				//5th row and 4 frames
				if (eAnimFrame[enemyIndex]>=4) eAnimFrame[enemyIndex] = 0;

				sprite.setTextureRect(IntRect(eAnimFrame[enemyIndex]*64, 5*64, 64, 64));
			}

			else if (eState[enemyIndex]==2 || eState[enemyIndex] ==3){//stunned or pulled skeleton
				
				//row 3, and there are 4 frames

				if (eAnimFrame[enemyIndex]>=4) eAnimFrame[enemyIndex] = 0;
				sprite.setTextureRect(IntRect(eAnimFrame[enemyIndex]*64, 3*64, 64, 64));
			}

			else if (!eOnGround[enemyIndex]){
				//skeleton is jumping; row 2 and 3 frames in there
				
				if (eAnimFrame[enemyIndex] >= 3) eAnimFrame[enemyIndex] = 0;

				sprite.setTextureRect(IntRect(eAnimFrame[enemyIndex]*64, 2*64, 64, 64));
			}

			else{ //skeleton is walking
				
				//total 8 frames for walking of skeleton; 4 in both row 0 and 1
				if (eAnimFrame[enemyIndex] >=8) eAnimFrame[enemyIndex] = 0;

				int row = eAnimFrame[enemyIndex] / 4; //row 0 or 1
				int col = eAnimFrame[enemyIndex] % 4; //col 0-3

				sprite.setTextureRect(IntRect(col*64, row*64, 64, 64));
			}

				if (eSpeed[enemyIndex]<0){
					sprite.setScale(Enemy_Scale, Enemy_Scale);
					sprite.setPosition(eX[enemyIndex]-32, eY[enemyIndex]-64);
				}
				else{
					sprite.setScale(-Enemy_Scale, Enemy_Scale);
					sprite.setPosition(eX[enemyIndex]+64+32, eY[enemyIndex]-64);
				}
	 }
}




//function for level 1
char level1(RenderWindow& window, int PlayerCharacter, int& totalScore, int player_lifecount, int combo, bool noDamage){

    const int screen_x = 1136;
    const int screen_y = 896;
    const int cell_size = 64;
    const int screen_height_cells = 14;
    const int screen_width_cells = 18;

	//loading the sprites
	Texture bgTex; 
	Sprite bgSprite;
	Texture blockTexture;
	Sprite blockSprite; 

	bgTex.loadFromFile("Assets/Sprites/world1.png");
	bgSprite.setTexture(bgTex);
	bgSprite.setPosition(0,0);

	blockTexture.loadFromFile("Assets/Sprites/block1.png"); //in this function, no need to add the directory inside the argument
	// because the files are in the same folder
	blockSprite.setTexture(blockTexture);

	Texture GhostAnimationsTexture;
	Sprite GhostAnimationsSprite;
	GhostAnimationsTexture.loadFromFile("Assets/Sprites/ghostss.png");
	GhostAnimationsSprite.setTexture(GhostAnimationsTexture);

	Texture SkeletonAnimationsTexture;
	Sprite SkeletonAnimationsSprite;
	SkeletonAnimationsTexture.loadFromFile("Assets/Sprites/skeletonss.png");
	SkeletonAnimationsSprite.setTexture(SkeletonAnimationsTexture);

	Texture greenPlayerAnimationsTexture;
	Sprite greenPlayerAnimationsSprite;
	greenPlayerAnimationsTexture.loadFromFile("Assets/Sprites/greenplayerss.png");
	greenPlayerAnimationsSprite.setTexture(greenPlayerAnimationsTexture);

	Texture yellowPlayerAnimationsTexture;
	Sprite yellowPlayerAnimationsSprite;
	yellowPlayerAnimationsTexture.loadFromFile("Assets/Sprites/yellowplayerss.png");
	yellowPlayerAnimationsSprite.setTexture(yellowPlayerAnimationsTexture);

	Texture shoeTexture; Sprite shoeSprite; 
	shoeTexture.loadFromFile("Assets/Sprites/shoe.png"); shoeSprite.setTexture(shoeTexture);

	Texture starTexture; Sprite starSprite;
	starTexture.loadFromFile("Assets/Sprites/star.png"); starSprite.setTexture(starTexture);

	Texture gunTexture; Sprite gunSprite;
	gunTexture.loadFromFile("Assets/Sprites/gun.png"); gunSprite.setTexture(gunTexture);

	Texture cellTexture; Sprite cellSprite;
	cellTexture.loadFromFile("Assets/Sprites/cell.png"); cellSprite.setTexture(cellTexture);


	Font font;
    if(!font.loadFromFile("Assets/Fonts/arial.TTF")){
        //using default if not found
    }

	//lvl array must remain same
		char** lvl; //lvl is a pointer to pointer to a character; 
	/* lvl is an array of pointers where at each index is pointing to another array; 
	this means that each index is a complete array thought of as a columns when 
	the arrays of multiple indexes of lvl are seen together;
	so the size of the pointer array gives the number of rows and the size of the 
	array at each pointer give the number of cols*/
	//creating level array
	//lvl is a pointer to a pointer to a char
	lvl = new char*[screen_height_cells]; //creating an array of pointers of size 

	for (int i = 0; i < screen_height_cells; i += 1)
	{
		lvl[i] = new char[screen_width_cells]; //now at each index of the pointer array, a new array of size width is stored. ;
		// this now creates a 2D-array

		for (int j = 0; j<screen_width_cells; j++){
			lvl[i][j] = ' ';
		}
	}

    //Music initialisation
	Music lvlMusic; //object lvlMusic of class Music; same thing
	lvlMusic.openFromFile("Assets/Sounds/level1.mp3");
	lvlMusic.setVolume(30);
	lvlMusic.play();
	lvlMusic.setLoop(true);

	// blocks printing function for level 1
    createlevel1Platforms(lvl);
	

	Sprite* currentPlayerSprite;
	if (PlayerCharacter == 2){
		currentPlayerSprite = &greenPlayerAnimationsSprite;
	}
	else {
		currentPlayerSprite = &yellowPlayerAnimationsSprite;
	}

    //player variablse
	float player_x = 500;
	float player_y = 6*64;

    float player_speed = 5.0f;
    player_speed = (PlayerCharacter==2)? 7.5f: 5.0f;
	player_lifecount = 3;
    float velocityY = 0;

	float terminal_Velocity = 20; //fixing for falling sprite's max vertical velocity that it could reach
	int PlayerHeight = 64;
	int PlayerWidth = 64;
	int damageCoolDownTimer = 0;
    bool onGround = true; //setting to true due to my requirement below in game loop
	// bool CanPassthePlatform = false; //to retain collision states with platforms
    bool up_button = false;

    int player_score = totalScore;
    noDamage = true;
    Clock levelClock;


	//tracking the player's next x and y position in pixels
	float offset_x = 0;
	float offset_y = 0;

	//horizontal speed of player in terms of players
	//wapis 7.5 krrni hai after testing


	const float jumpStrength = -23; // Initial jump velocity
	const float gravity = 1; // Gravitational acceleration; its positive as its increase vy;

	bool isJumping = false;  // Track if jumping

	bool up_collide = false;
	bool left_collide = false;
	bool right_collide = false;


	

	//	Vaccum Variables
    float vaccumrange = (PlayerCharacter ==1)? 300.0f: 250.0f;
    float vaccum_width_factor = (PlayerCharacter == 1)? 1.2f:1.0f;
	bool VaccumUp = false;
	bool VaccumDown = false;
	bool VaccumRight = false;
	bool VaccumLeft = false;
	bool lastUp = false; bool lastDown =false; bool lastRight=false; bool lastLeft=false;

	float vaccum_pull_speed = 5.0f;
	 //width factor comes from the angle. 1.0f is the standard value of a 45 degree cone  i implemented
	 //radius of my vaccum

	int CapturedEnemies[5]; //hardcoding the array to 5 right now because the max requirement of phase 1 is 5 in vacuum
	int captured_count = 0;
	int vacuum_cap = 3; //max limit of vacum
	int game_level = 1;

    for (int i = 0; i<5; i++){
	CapturedEnemies[i] = -1; //setting -1 for empty slot right now
}

// projectile variables

bool isProjectile[12];
float ProjectileVy[12];
float ProjectileVx[12];
int ProjectileState[12]; //0 for flying, 1 for rolling and 2 for bouncing
int ProjectilelifeTimer[12];

for (int i = 0; i<12; i++){
	isProjectile[i] = false;
	ProjectileVy[i] = 0;
	ProjectileVx[i] = 0;
	ProjectileState[i] = 0;
	ProjectilelifeTimer[i] = 0;
}

	const float Enemy_Scale = 2.0f;
	
//Level one enemies order inside the array: 0-7 indexes for ghosts, 8-11 for skeletons

	float ghost_spawn_points_x[8] = {64, 192, 192, 768, 896, 320, 640, 768};
	float ghost_spawn_points_y[8] = {320, 512, 768, 768, 320, 128, 128, 512};

	float skeleton_spawn_points_x[4] = {256, 960, 384, 960}; 
	float skeleton_spawn_points_y[4] {320, 768, 768, 512};

	//now setting two arrays to tracks enemies x and y in the game;

	// float eX[12] = {64*Enemy_Scale, 192*Enemy_Scale, 192*Enemy_Scale, 768*Enemy_Scale, 896*Enemy_Scale, 320*Enemy_Scale, 640*Enemy_Scale,  768*Enemy_Scale, 256*Enemy_Scale,
	// 	 960*Enemy_Scale, 384*Enemy_Scale, 960*Enemy_Scale};
	// float eY[12] = {320*Enemy_Scale, 512*Enemy_Scale, 768*Enemy_Scale, 768*Enemy_Scale, 320*Enemy_Scale, 128*Enemy_Scale, 128*Enemy_Scale, 512*Enemy_Scale, 
	// 	320*Enemy_Scale, 768*Enemy_Scale, 768*Enemy_Scale, 512*Enemy_Scale}; 

	float eX[12] = {64, 192, 192, 768, 896, 320, 640, 768, 256, 960, 384, 960};
	float eY[12] = {320, 512, 768, 768, 320, 128, 128, 512, 320, 768, 768, 512};
	float eSpeed[12];
	float eVelocityY[12]; //vertical velocity of skeletons
	int eHeight[12];
	int eWidth[12];
	int eState[12]; //0 for dead, 1 for alive as normal, 2 for stun, 3 for when being pulled, and 4 for when completely sucked and captured
	int eType[12];//0 for ghost, 1 for enemy
	int eStuntimer[12]; //i will store the stun times of all the enemies in this array
	bool eOnGround[12]; //checking if enemy is on ground
	int eJumpCooldown[12]; //jump cooldown down timer for skeleton; will change size later
	int eFrameSpeed[2] = {2, 8}; // 0 index is ghost 1 is skeleton
	
	
	//intializing ghost
	for (int i = 0; i<8; i++){
		eType[i] = 0; //ghost
		eWidth[i] = 64;
		eHeight[i] = 64;
		eSpeed[i] = (i%2 == 0)? 2.5f: -2.5f; //to alternate
		eState[i] = 1; //1 = normal, 2 = stunned, 3 = pulled, 4 = dead
		eStuntimer[i] = 0;
		eVelocityY[i] = 0; //no vertical of ghosts; might change size of them to 4
		eOnGround[i] = false;
		eJumpCooldown[i] = 0;

		//spawing enemy by calling the spwan function by reference

		if (spawn_enemy(lvl, eX[i], eY[i], ghost_spawn_points_x[i], 
		ghost_spawn_points_y[i], cell_size, screen_height_cells, screen_width_cells )){
			//enemies spawned
		}

		// else{
		// 	eX[i] = (i+2)*64;
		// 	eY[i] = 8*64;
		// }
			
	}

	for (int i = 8; i<12; i++){
		eType[i] = 1; //skeleton
		// eX[i] = (i-6)*64;
		// eY[i] = 10*64;
		eWidth[i] = 64;
		eHeight[i] = 64;
		eSpeed[i] = ((i-8)%2==0)? 4.0f: -4.0f; //skeleton faster than ghost
		eState[i] = 1;//normal
		eStuntimer[i] = 0;
		eVelocityY[i] = 0;
		eOnGround[i] = false;
		eJumpCooldown[i] = rand() % 180;

		if (spawn_enemy(lvl, eX[i], eY[i], skeleton_spawn_points_x[i-8], 
		skeleton_spawn_points_y[i-8], cell_size, screen_height_cells, screen_width_cells )){
			//skeletons spawned
		}

		// else{
		// 	eX[i] = (i-6*64);
		// 	eY[i] = 10*64;
		// }
	}
//Animation Variables
	// a function for timeelapsed is also allowed; reminder to try using that somewhere
	int stunPeriod = 60; //setting it to one 60 frames meaning 1 sec; i might change this later to 90 frames depending on game requirement 

	//effect of powerups on the vaccum device: - increase in range should increase it's vertical range in A and D and horizontal in W and S;

	//animation variables for enemies and projectiles

	int eAnimFrame[12];//to track which frame an enemy is in right now; basically the sub-parts or sub-sprites of a single movement are all one individual frame; 
	int eAnimTimer[12]; //frame timer for each enemy; 
	int ghostframespeed = 5; //frames to wait before updating enemy animation 
	int skeletonFramespeed = 6;

	int playerAnimFrame = 0; 
	int playerAnimTimer = 0;  
	int playerFrameSpeed = 5;
	bool PlayerFacingRight = true;
	int playerDeathAnimTimer = 0;
	Sprite eSprite[12]; //independent sprite for each enemy


	//initializing
	for (int i =0; i<12; i++){
		eAnimFrame[i] = 0;
		eAnimTimer[i] = 0;

		if (eType[i] == 0)
			eSprite[i].setTexture(GhostAnimationsTexture);
		else eSprite[i].setTexture(SkeletonAnimationsTexture);

		
	}

	//initializing powerUps Arrays

	const int max_PU = 5;
	float puX[max_PU];
	float puY[max_PU];
	int puType[max_PU];
	bool puActive[max_PU];
	
	for (int i = 0; i <max_PU; i++){
		puActive[i] = false;
	}
	

	//bounding box variables of the player
	char top_left = '\0';
	char top_right = '\0';
	char top_mid = '\0';

	char left_mid = '\0';
	char right_mid = '\0';

	char bottom_left = '\0';
	char bottom_right = '\0';
	char bottom_mid = '\0';


	//to predict one further away from the bounding box of the player
	char bottom_left_down = '\0';
	char bottom_right_down = '\0';
	char bottom_mid_down = '\0';

	char top_right_up = '\0';
	char top_mid_up = '\0';
	char top_left_up = '\0';

	
	
	
	static bool eKeypressed = false;
	static bool rKeypressed = false;
	int game_state = 0; // 0 for home screen, 1 for main menu, 2 for game
	

	PlayerCharacter; //1 for yellow character and 2 for green
	bool playerDead = false;
	bool crouching = false;
	bool EnterwasPressed = false;
	// Sprite* currentPlayerSprite; //sprite pointer 
    int deathAnimationTimer = 0; const int deathAnimationDuration = 90;

	while (window.isOpen())  //game loop
	{

		Event ev;
		while (window.pollEvent(ev))
		{
			if (ev.type == Event::Closed) 
			{
				window.close();
			}
		}

		if (Keyboard::isKeyPressed(Keyboard::Escape)){
            lvlMusic.stop();
            for (int i = 0; i<screen_height_cells; i++){
					delete[] lvl[i];
			}
		    delete[] lvl;
			// window.close();
            return 'Q'; //quit
		}

        if (playerDead){
            deathAnimationTimer++;

            window.clear();
            display_level(window, lvl, bgTex, bgSprite, blockTexture, blockSprite, screen_height_cells, screen_width_cells,
            cell_size, false);
            displaytheHUD(window, player_lifecount, player_score, 1, font);

            PlayerAnimation(player_x, player_y, velocityY, playerAnimTimer, playerAnimFrame, playerFrameSpeed, *currentPlayerSprite, 
            onGround, PlayerFacingRight, false, false, PlayerHeight, PlayerWidth, false, false, true);
            window.draw(*currentPlayerSprite);

            for (int i = 0; i<12; i++){
                if (eState[i] == 0 || eState[i] == 4) continue;
                EnemAnimation(i, eType, eState, eSpeed, eX, eY, eAnimFrame, eAnimTimer, ghostframespeed, skeletonFramespeed, 
                isProjectile, eSprite, eOnGround, eWidth, eHeight, Enemy_Scale);
                window.draw(eSprite[i]);
            }

            window.display();

            if (deathAnimationTimer >= deathAnimationDuration){
                lvlMusic.stop();
                for (int i = 0; i<screen_height_cells; i++){
                    delete[] lvl[i];
                }
                delete[] lvl;
                return 'L'; //lost
            }
            continue; //skip the rest of loop if player is dead
        }
		bool PlayerMovingLeft = Keyboard::isKeyPressed(Keyboard::Left);
		bool PlayerMovingRight = Keyboard::isKeyPressed(Keyboard::Right);
		crouching = Keyboard::isKeyPressed(Keyboard::Down);
		damageCoolDownTimer++;


		if (Keyboard::isKeyPressed(Keyboard::Right)){
			offset_x = player_x + player_speed;
			// Bounds checking to prevent segmentation faults
			int top_row = (int)(player_y / cell_size);
			int mid_row = (int)(player_y + PlayerHeight/2) / cell_size;
			int bottom_row = (int)(player_y + PlayerHeight - 1) / cell_size;
			int right_col = (int)(offset_x + PlayerWidth - 1) / cell_size;
			
			if (top_row < 0) top_row = 0;
			if (top_row >= 14) top_row = 13;
			if (mid_row < 0) mid_row = 0;
			if (mid_row >= 14) mid_row = 13;
			if (bottom_row < 0) bottom_row = 0;
			if (bottom_row >= 14) bottom_row = 13;
			if (right_col < 0) right_col = 0;
			if (right_col >= 18) right_col = 17;

			top_right = lvl[top_row][right_col];
			//when the right key is pressed, there's no change in y; player's x becomes offset_x and added to width; -1 is added because the player starts at 0
			//and occupies a width of 96(0-95); so to represent that, im subtracting one; same for Player's Height

			right_mid = lvl[mid_row][right_col];
			bottom_right = lvl[bottom_row][right_col];

			if ((top_right!= '#')&&(right_mid!='#')&&(bottom_right!='#')){
				player_x = offset_x;
			}

		}

		if (Keyboard::isKeyPressed(Keyboard::Left)){
			offset_x = player_x - player_speed; // the next x position of the player
			// Bounds checking to prevent segmentation faults
			int top_row = (int)(player_y) / cell_size;
			int mid_row = (int)(player_y + PlayerHeight/2) / cell_size;
			int bottom_row = (int)(player_y + PlayerHeight - 1) / cell_size;
			int left_col = (int)(offset_x) / cell_size;
			
			if (top_row < 0) top_row = 0;
			if (top_row >= 14) top_row = 13;
			if (mid_row < 0) mid_row = 0;
			if (mid_row >= 14) mid_row = 13;
			if (bottom_row < 0) bottom_row = 0;
			if (bottom_row >= 14) bottom_row = 13;
			if (left_col < 0) left_col = 0;
			if (left_col >= 18) left_col = 17;
					
			top_left = lvl[top_row][left_col];
			left_mid = lvl[mid_row][left_col];
			bottom_left = lvl[bottom_row][left_col];

				if ((top_left!='#')&&(left_mid!='#')&&(bottom_left!='#')){
						player_x = offset_x;
				}
		}

		
		if ((Keyboard::isKeyPressed(Keyboard::Up))&& onGround && !up_button){

			velocityY =  jumpStrength;
			// onGround = false;
			up_button = true;

		}

		if (!Keyboard::isKeyPressed(Keyboard::Up)){
			up_button = false;
		}

		//only check collision and decrease life count on collision when enemy is not being pulled by vaccum or captured
		// if (framecount == 0 && !Pulling && ghost_x > 0){ //for captured enemies, x is negative

		//Updating the projectiles movement

		for (int i = 0; i<12; i++){
			if(isProjectile[i]){
				movementofProjectile(lvl, i, eX, eY, eWidth,eHeight, isProjectile,  ProjectileVx, ProjectileVy,  ProjectileState,  cell_size, gravity, 
 screen_width_cells, screen_height_cells, ProjectilelifeTimer, eState, eType, puX, puY, puType, puActive, max_PU);
			}
		}

		//projectile enemy collision

		for (int i = 0; i<12; i++){
			if (isProjectile[i]){

				checkingProjectileEnemyCollision(i, ProjectileVx, ProjectileVy, isProjectile, ProjectileState, ProjectilelifeTimer, eState, eType, eX,  eY,  eWidth, 
				eHeight,  player_score, combo, 12);
			}
		}

		//Enemy Movement Loop
		for (int i = 0; i<12; i++){

			if (isProjectile[i]) continue;

			if ((eState[i]== 0 || eState[i]==4)) continue;

			if ((eState[i]==1)&&(eX[i]>0)){
				if ((eType[i]==0)){
					float ghost_offset_x = 0;
					ghost_horizontal_motion(lvl, cell_size, ghost_offset_x, eSpeed[i], eHeight[i], eWidth[i], 
					eX[i], eY[i]);

				}

				else if (eType[i] == 1){
					skeleton_horizontal_movement(lvl, cell_size, eSpeed[i], 
					eHeight[i], eWidth[i], eX[i], eY[i]);

					float skel_offset_y = 0;
					bool dummyDrop = false;
					player_gravity_vertical_collisions(lvl, skel_offset_y, eVelocityY[i], 
					eOnGround[i], gravity, terminal_Velocity, eX[i], eY[i], cell_size, eHeight[i], 
					eWidth[i], dummyDrop);

				skeleton_jump_decision(lvl, eSpeed[i], eVelocityY[i], eOnGround[i], eX[i], eY[i], cell_size, screen_height_cells, screen_width_cells, eJumpCooldown[i]);
				}

				if (CheckCollision(player_x, player_y, PlayerHeight, PlayerWidth, eX[i], eY[i], eWidth[i], eHeight[i])){
					if (damageCoolDownTimer>60){
						player_lifecount--;
						damageCoolDownTimer = 0;
                        DamagePenalty(player_score, combo);
                        noDamage = false;
					}
					
					if (player_lifecount <= 0){
						playerDead = true;
						deathAnimationTimer = 0;
                        DeathPenalty(player_score, combo);
                        totalScore = player_score;
						lvlMusic.stop();

						// for (int i = 0; i<screen_height_cells; i++){
						// 	delete[] lvl[i];
						// }
						// delete[] lvl;
						// return 'D';

					}
					else{ //respawn
						player_x = 500;
					    player_y = 6*64; 
					}
					break;

			}
			
		}
	}

		//Vaccum controls

		VaccumUp = false;
		VaccumDown = false;
		VaccumRight = false;
		VaccumLeft = false;
		bool Spacepressed = false;

		if (Keyboard::isKeyPressed(Keyboard::W)){
			VaccumUp = true;
			lastUp = true;
			lastDown = lastRight = lastLeft = false;
		} 
		if (Keyboard::isKeyPressed(Keyboard::A)){
			VaccumLeft = true;
			lastLeft = true;
			lastUp = lastDown = lastRight = false;
		} 
		if (Keyboard::isKeyPressed(Keyboard::S)){
			VaccumDown = true;
			lastDown = true;
			lastUp = lastRight = lastLeft = false;
		} 
		if (Keyboard::isKeyPressed(Keyboard::D)) {
			VaccumRight = true;
			lastRight = true;
			lastUp = lastDown = lastLeft = false;
			
		}

		// float current_vac_arc = (power_multiplier < 1.0)? 0.5f : 1.0f;

		Spacepressed = false;
		if (Keyboard::isKeyPressed(Keyboard::Space)) Spacepressed = true;

		if (!Spacepressed){
			//resetting all enemies that were only stunned and then left before pulling


			for (int i = 0; i<12; i++){
				if (eState[i] == 2){ //if enemy was stunned and now space is not being pressed
					eState[i] = 1; //setting that enemy's state back to alive rather than stunned
					eStuntimer[i] = 0;
					// Pulling[i] = false;
				

				if (eType[i]==0){
					eSpeed[i] = (eSpeed[i]>=0)? 2.5f :-2.5f;
				}

				else if (eType[i] == 1){
					eSpeed[i] = (eSpeed[i] >=0)? 4.0f: -4.0f;
				}
			}
		}
	}
	//vacuum stun 
		if (Spacepressed){
			VacuumdetectPowerup(player_x, player_y, puX, puY, puActive, max_PU,
vaccumrange, VaccumUp, VaccumDown, VaccumRight, VaccumLeft, true, vaccum_width_factor); //since space is pressed, pulling is true

			
			for(int i = 0; i<12; i++){

				if ((eState[i]==0)||(eState[i]==4)) continue; //if dead or captured, skip that iteration

				bool already_processing = (eState[i]==2 || eState[i]==3); //the enemy was already stunned or pulled
				bool has_more_space = (captured_count < vacuum_cap);

				bool in_range = detectedByVacuum(vaccumrange, player_x, player_y, PlayerHeight, PlayerWidth, 
	 				eY[i],  eX[i],  eHeight[i], eWidth[i]);

				bool in_direction = inVaccumDirection( VaccumUp,  VaccumDown,  VaccumRight, VaccumLeft,
	 				player_x, player_y,  eX[i],  eY[i], vaccum_width_factor);

			
				if (has_more_space || already_processing)
				{
				
					if (in_range && in_direction){//and is in range and direction of vacuum
					//stunning the enemy
						if (eState[i]==1){ //if enemy is normal

							eState[i] = 2;
							eStuntimer[i] = 0;
							eSpeed[i] = 0;
				}

					else if (eState[i]==2){//if stunned then increasing its stun time
						eStuntimer[i]++;

						if (eStuntimer[i] >= stunPeriod){ //if stun duration is completed
							eState[i] = 3;// state of being pulled
						}
				}
				
				//else the enemy escaped stun 
			
			}
		}
	}
}

//now for the enemies that were stunned for 1 sec and are to be pulled
	for (int i = 0; i<12; i++){
		if (eState[i] == 3){

					float PlayerCenterX = player_x + PlayerWidth/2;
					float PlayerCenterY = player_y + PlayerHeight/2;
					float EnemyCenterX = eX[i] + eWidth[i]/2;
					float EnemyCenterY = eY[i] + eHeight[i]/2;

					float d_X = PlayerCenterX - EnemyCenterX;
					float d_Y = PlayerCenterY - EnemyCenterY;
					float dist = sqrt(d_X*d_X + d_Y*d_Y);

					if (dist>30){

						//if create the pull speeds in the form of d_X * vaccum pull speed, it would start almost teleporting for greater d_X values;
						//dividing dx and dy by distances normalizes these vectors into a unit vector; so they come between -1 and 1 after this. 
						// and are later scaled according to the size of the speed;
						// e.g. dx_distance - -0.7 * vac speed = the speed you need per frame to be applied to enemies x pos
						// this can ensure that that pull speed were applying is balanced out between x and y 
						float x_pull = (d_X/dist)*vaccum_pull_speed;
						float y_pull = (d_Y/dist)*vaccum_pull_speed;

						eX[i] += x_pull;
						eY[i] += y_pull;
					}

					else{//enemy is close enough to be captured

						if (captured_count < vacuum_cap){
							CapturedEnemies[captured_count] = i;
							captured_count++; //after storing the index of the captured enemy, increasing the capture count; 
							//by doing this, captured_count can act both as an size of this array and in next line come back to its actual count which is one more than what in array size

							eState[i] = 4; //captured state
							eX[i] = -1000; eY[i] = -1000;
							eStuntimer[i] = 0;
							// captured_count++;
                            CapturePoints(player_score, eType[i]);
						}

						else{
							eState[i] = 1;
							eStuntimer[i]= 0;

							if (eType[i] == 0){
								eSpeed[i] = (eSpeed[i] > 0)? 2.5f: -2.5f;
							}

							else if (eType[i] ==1){
								eSpeed[i] = (eSpeed[i] > 0)? 4.0f: -4.0f;
							}


						}
			}

	}
}
	
	//Shooting inputs

	if (Keyboard::isKeyPressed(Keyboard::E)){
		if (!eKeypressed){ //to shoot once per press only
			//function call
			shootSingleEnemy( captured_count,  CapturedEnemies,  ProjectileVx, 
			ProjectileVy, isProjectile, ProjectileState,  eState, eX,  eY,  player_x,  player_y, 
			PlayerWidth,  PlayerHeight,  lastUp, lastDown,  lastLeft,  lastRight );

			eKeypressed = true; 
		}
		
	}

	else{
			eKeypressed = false;// if the key was already true, now we set it to false so that it can by utilized to run the ftn in next loop
		}

	if (Keyboard::isKeyPressed(Keyboard::R)){
		if (!rKeypressed){
			
			shootMultipleEnemies(captured_count,  CapturedEnemies,  ProjectileVx, 
			ProjectileVy, isProjectile, ProjectileState,  eState, eX,  eY,  player_x,  player_y, 
			PlayerWidth,  PlayerHeight,  lastUp, lastDown,  lastLeft,  lastRight );

			rKeypressed = true;
		}
		
	}

	else{
			rKeypressed = false;
		}

		//pressing escape to close
		if (Keyboard::isKeyPressed(Keyboard::Escape))
		{
			window.close();
		}

        PowerupGravity(lvl, puX, puY, puActive, max_PU, cell_size, screen_height_cells, screen_width_cells);
		window.clear();
		
		//All Functions
		display_level(window, lvl, bgTex, bgSprite, blockTexture, blockSprite, screen_height_cells, screen_width_cells, cell_size, false);
        displaytheHUD(window, player_lifecount, player_score, 1, font);

		player_gravity_vertical_collisions(lvl,offset_y,velocityY,onGround,gravity,terminal_Velocity, 
			player_x, player_y, cell_size, PlayerHeight, PlayerWidth, crouching);

		//animating and drawing the player
		PlayerAnimation(player_x, player_y, velocityY, playerAnimTimer, playerAnimFrame, playerFrameSpeed, 
*currentPlayerSprite, onGround, PlayerFacingRight, PlayerMovingLeft, PlayerMovingRight, PlayerHeight, PlayerWidth, Spacepressed, crouching, playerDead);

		window.draw(*currentPlayerSprite);

		//drawing the power ups

		for (int i = 0;i<max_PU; i++){
			if (puActive[i]){
				
				if (puType[i]==0){
					shoeSprite.setPosition(puX[i], puY[i]);
					shoeSprite.setScale(3.0f, 3.0f);
					window.draw(shoeSprite);
				} 
				else if (puType[i]==1){
					gunSprite.setPosition(puX[i], puY[i]);
					gunSprite.setScale(3.0f, 3.0f);
					window.draw(gunSprite);
				}
				else if (puType[i]==2){
					cellSprite.setPosition(puX[i], puY[i]);
					cellSprite.setScale(3.0f, 3.0f);
					window.draw(cellSprite);
				} 
				else if (puType[i]==3){
					starSprite.setPosition(puX[i], puY[i]);
					starSprite.setScale(3.0f, 3.0f);
					window.draw(starSprite);
				}

				if (CheckCollision(player_x, player_y, PlayerHeight, PlayerWidth, puX[i], puY[i], 64, 64)){
					puActive[i] = false;//deactivate the powerUp

                    applyPowerUp(puType[i], player_speed, vaccumrange, vaccum_width_factor, player_lifecount);

					// if (puType[i]==0){//shoe to increase speed
					// 	player_speed = player_speed*2;
					// }
					// else if (puType[i]==1){//gun to increase range
					// 	 vaccum_width_factor = vaccum_width_factor * 1.5;
					// }
					// else if (puType[i]==2){//cell to increase power
					// 	vaccumrange = vaccumrange*1.8;
					// }
					// else if (puType[i]==3){//star that increases life count
					// 	player_lifecount++;
					// }
				}
			}
		}

		//drawing the enemies

		for (int i = 0; i<12; i++){
			if (eState[i]==4 || eState[i] == 0) continue; //not drawing the captured enemies

			EnemAnimation(i, eType, eState, eSpeed, eX, eY, eAnimFrame, eAnimTimer, 
			ghostframespeed, skeletonFramespeed, isProjectile, eSprite, eOnGround, eWidth, eHeight, Enemy_Scale);

			window.draw(eSprite[i]);	
		}


		window.display();

		bool alldead = true;
		for (int i = 0; i<12; i++){
			if (eState[i]==1 || eState[i] ==2 || eState[i] ==3){
				alldead = false;
				break;
			}
		}

		if (alldead){
            float timeTaken = levelClock.getElapsedTime().asSeconds();
            LevelClearBonus(player_score, 1, timeTaken, noDamage);
            totalScore = player_score;

			lvlMusic.stop();

			for (int i = 0; i<screen_height_cells; i++){
				delete[] lvl[i];
			}
			delete[] lvl;
			
			return 'W'; //level completed with a Win
		} 

        // if (player_lifecount <=0){
        //     DeathPenalty(player_score, combo);
        //     totalScore = player_score;
        //     lvlMusic.stop();

		// 	// for (int i = 0; i<screen_height_cells; i++){
		// 	// 	delete[] lvl[i];
		// 	// }
		// 	// delete[] lvl;
		// 	// return 'L'; //lost

        // }
	}

	lvlMusic.stop();
	for (int i = 0; i<screen_height_cells; i++){
				delete[] lvl[i];
			}
		delete[] lvl;
		return 'Q'; //level completed

	} 


// function for level 2
char level2(RenderWindow &window, int PlayerCharacter, int&totalScore, int& L2lifecount, int& L2Combo, bool& L2NoDamage){

    L2lifecount = 3;
    int player_score = totalScore;
    L2NoDamage = true;
    L2Combo = 0;

    const int cell_size = 64; //each cell is of 64 pixels; 
	const int screen_height_cells = 14; // screen size was 836; height means no. of cells in y; 836/ 64 = total cells in y;
	const int screen_width_cells = 18; // 1136/64 = 18;

	//loading the sprites
	Texture bgTex; 
	Sprite bgSprite;
	Texture blockTexture;
	Sprite blockSprite; 

	bgTex.loadFromFile("Assets/Sprites/world2.png");
	bgSprite.setTexture(bgTex);
	bgSprite.setPosition(0,0);

	blockTexture.loadFromFile("Assets/Sprites/block2.png"); //in this function, no need to add the directory inside the argument
	// because the files are in the same folder
	blockSprite.setTexture(blockTexture);

	Texture GhostAnimationsTexture;
	Sprite GhostAnimationsSprite;
	GhostAnimationsTexture.loadFromFile("Assets/Sprites/ghost.png");
	GhostAnimationsSprite.setTexture(GhostAnimationsTexture);

	Texture SkeletonAnimationsTexture;
	Sprite SkeletonAnimationsSprite;
	SkeletonAnimationsTexture.loadFromFile("Assets/Sprites/Skeleton.png");
	SkeletonAnimationsSprite.setTexture(SkeletonAnimationsTexture);

	Texture greenPlayerAnimationsTexture;
	Sprite greenPlayerAnimationsSprite;
	greenPlayerAnimationsTexture.loadFromFile("Assets/Sprites/player.png");
	greenPlayerAnimationsSprite.setTexture(greenPlayerAnimationsTexture);

	Texture yellowPlayerAnimationsTexture;
	Sprite yellowPlayerAnimationsSprite;
	yellowPlayerAnimationsTexture.loadFromFile("Assets/Sprites/player.png");
	yellowPlayerAnimationsSprite.setTexture(yellowPlayerAnimationsTexture);

    Texture ChelnovAnimationsTexture;
	Sprite ChelnovAnimationsSprite;
	ChelnovAnimationsTexture.loadFromFile("Assets/Sprites/1.png");
	ChelnovAnimationsSprite.setTexture(ChelnovAnimationsTexture);

    Texture InvAnimationsTexture;
	Sprite InvAnimationsSprite;
	InvAnimationsTexture.loadFromFile("Assets/Sprites/2.png");
	InvAnimationsSprite.setTexture(InvAnimationsTexture);

     Texture slopeUpTex, slopeDownTex;
    Sprite slopeUpSprite, slopeDownSprite;
    slopeUpTex.loadFromFile("Assets/Sprites/slope_up.png");
    slopeDownTex.loadFromFile("Assets/Sprites/slope_down.png");
    slopeUpSprite.setTexture(slopeUpTex);
    slopeDownSprite.setTexture(slopeDownTex);

    // Texture PlayerT; Sprite PlayerS;
    // PlayerT.loadFromFile("player.png"); PlayerS.setTexture(PlayerT);

    //powerup textures

    Texture shoeTexture; Sprite shoeSprite; 
	shoeTexture.loadFromFile("Assets/Sprites/shoe.png"); shoeSprite.setTexture(shoeTexture);

	Texture starTexture; Sprite starSprite;
	starTexture.loadFromFile("Assets/Sprites/star.png"); starSprite.setTexture(starTexture);

	Texture gunTexture; Sprite gunSprite;
	gunTexture.loadFromFile("Assets/Sprites/gun.png"); gunSprite.setTexture(gunTexture);

	Texture cellTexture; Sprite cellSprite;
	cellTexture.loadFromFile("Assets/Sprites/cell.png"); cellSprite.setTexture(cellTexture);

    Font font;
    font.loadFromFile("Assets/Fonts/arial.TTF");

	char** lvl; //lvl is a pointer to pointer to a character; 
	
	lvl = new char*[screen_height_cells]; //creating an array of pointers of size 

	for (int i = 0; i < screen_height_cells; i += 1)
	{
		lvl[i] = new char[screen_width_cells]; 

		for (int j = 0; j<screen_width_cells; j++){
			lvl[i][j] = ' ';
		}
	}

    //music of level 2
	Music lvlMusic; //object lvlMusic of class Music; same thing
	lvlMusic.openFromFile("Assets/Sounds/level2.mp3");
	lvlMusic.setVolume(30);
	lvlMusic.play();
	lvlMusic.setLoop(true);

    // adding borders borders
	printHorizontalBlocks(lvl, 0, 0, 18);
	printHorizontalBlocks(lvl, 13, 0, 18);
	printVerticalBlocks(lvl, 1, 0, 12);
	printVerticalBlocks(lvl, 1, 17, 12);
    generate_level_2(lvl, screen_height_cells, screen_width_cells);
		
	//player sprite setup
    Sprite* currentPlayerSprite;
    if (PlayerCharacter == 2){
        currentPlayerSprite = &greenPlayerAnimationsSprite;
    }
    else{
        currentPlayerSprite = &yellowPlayerAnimationsSprite;
    }

    //player variablse
	float player_x = 8*64;
	float player_y = 11*64;

    float player_speed = 5.0f;
    player_speed = (PlayerCharacter==2)? 7.5f: 5.0f;
    float velocityY = 0;

	float terminal_Velocity = 20; //fixing for falling sprite's max vertical velocity that it could reach
	int PlayerHeight = 64;
	int PlayerWidth = 64;
	int damageCoolDownTimer = 0;
    bool onGround = true; //setting to true due to my requirement below in game loop
	// bool CanPassthePlatform = false; //to retain collision states with platforms
    bool up_button = false;

    Clock levelClock;

	//tracking the player's next x and y position in pixels
	float offset_x = 0;
	float offset_y = 0;

	const float jumpStrength = -23; // Initial jump velocity
	const float gravity = 1; // Gravitational acceleration; its positive as its increase vy;

	bool isJumping = false;  // Track if jumping

	bool up_collide = false;
	bool left_collide = false;
	bool right_collide = false;

	// Chelnov Fire Ball Variables
    const int MAX_FIREBALLS = 5; // Maximum fire balls on screen
    float fireball_X[MAX_FIREBALLS];
    float fireball_Y[MAX_FIREBALLS];
    float fireball_SpeedX[MAX_FIREBALLS]; // Direction: positive = right, negative = left
    bool fireball_Active[MAX_FIREBALLS];
    int chelnov_FireTimer[20]; // Timer for each Chelnov (240 frames = 4 seconds at 60fps)
    
    Texture FireBallTexture;
    Sprite FireBallSprite;
    FireBallTexture.loadFromFile("Assets/Sprites/fire_ball.png");
    FireBallSprite.setTexture(FireBallTexture);
    
    // Initialize fire balls
    for (int i = 0; i < MAX_FIREBALLS; i++) {
        fireball_Active[i] = false;
        fireball_X[i] = 0;
        fireball_Y[i] = 0;
        fireball_SpeedX[i] = 0;
    }
    
    // Initialize Chelnov fire timers
    for (int i = 0; i < 20; i++) {
        chelnov_FireTimer[i] = 0;
    }
	//	Vaccum Variables
    float vaccumrange = (PlayerCharacter ==1)? 300.0f: 250.0f;
    float vaccum_width_factor = (PlayerCharacter == 1)? 1.2f:1.0f;
	bool VaccumUp = false;
	bool VaccumDown = false;
	bool VaccumRight = false;
	bool VaccumLeft = false;
	bool lastUp = false; bool lastDown =false; bool lastRight=false; bool lastLeft=false;
	float vaccum_pull_speed = 5.0f;

	 //width factor comes from the angle. 1.0f is the standard value of a 45 degree cone  i implemented
	 //radius of my vaccum

	int CapturedEnemies[5]; //hardcoding the array to 5 right now because the max requirement of phase 1 is 5 in vacuum
	int captured_count = 0;
	int vacuum_cap = 5; //max limit of vacum for this level is 5

    for (int i = 0; i<5; i++){
	CapturedEnemies[i] = -1; //setting -1 for empty slot right now
}

    // projectile variables

    const int nE = 20; //number of enemies in level 2
    bool isProjectile[nE];
    float ProjectileVy[nE];
    float ProjectileVx[nE];
    int ProjectileState[nE]; //0 for flying, 1 for rolling and 2 for bouncing
    int ProjectilelifeTimer[nE];

    for (int i = 0; i<20; i++){
        isProjectile[i] = false;
        ProjectileVy[i] = 0;
        ProjectileVx[i] = 0;
        ProjectileState[i] = 0;
        ProjectilelifeTimer[i] = 0;
    }

    const float Enemy_Scale = 2.0f;

    //level 2 has 20 enemies: 4 ghosts, 9 skeletons, 4 chelnov, 3 invisble mans

    float eX[nE];
    float eY[nE];
    float eSpeed[nE];
    float eVelocityY[nE];
    int eHeight[nE];
    int eWidth[nE];
    int eState[nE];
    int eType[nE];
    int eStuntimer[nE];
    bool eOnGround[nE];
    int eJumpCooldown[nE];
    bool Pulling[nE];
    int eTeleportTimer[nE];     // Frames until next teleport

    Clock spawnClock;
    int current_e_index = 0;
    const float spawn_interval = 1.0f;
	bool enemy_active[nE];

	// Initialize level 2 enemies
		for (int i = 0; i < 20; i++) {
			eX[i] = 0;
			eY[i] = 0;
			eState[i] = 1;
			eStuntimer[i] = 0;
			enemy_active[i] = false;
			eWidth[i] = 64;
			eHeight[i] = 64;
			
			// Assign enemy types for Level 2
			if (i < 4) {
				eType[i] = 0;  // Ghosts (enemies 0-3)
				eSpeed[i] = (i % 2 == 0) ? 2.5f : -2.5f;
			}
			else if (i < 13) {
				eType[i] = 1;  // Skeletons (enemies 4-12)
				eSpeed[i] = (i % 2 == 0) ? 4.0f : -4.0f;
				eVelocityY[i] = 0;
				eOnGround[i] = false;
				eJumpCooldown[i] = rand() % 60;  // Random initial cooldown (0-1 seconds)
			}
			else if (i < 17) {
				eType[i] = 2;  // Chelnov (enemies 13-16)
				eSpeed[i] = (i % 2 == 0) ? 3.0f : -3.0f;
				eVelocityY[i] = 0;
				eOnGround[i] = false;
				eJumpCooldown[i] = rand() % 90;  // Random initial cooldown (0-1.5 seconds)
			}
			else {
				eType[i] = 3;  // Invisible Man (enemies 17-19)
				eSpeed[i] = (i % 2 == 0) ? 3.5f : -3.5f;
				eTeleportTimer[i] = 240 + rand() % 60;      // Random 4-5sec/240-299 frames  until first teleport 
			}
		}

     //generating random positions for all 20 enemies
    randomized_enemy_pos(lvl, eX, eY, 20, cell_size, screen_height_cells, screen_width_cells);

    //Animation Variables
	// a function for timeelapsed is also allowed; reminder to try using that somewhere
	int stunPeriod = 60; //setting it to one 60 frames meaning 1 sec; i might change this later to 90 frames depending on game requirement 

	//animation variables for enemies and projectiles

	int eAnimFrame[nE];//to track which frame an enemy is in right now; basically the sub-parts or sub-sprites of a single movement are all one individual frame; 
	int eAnimTimer[nE]; //frame timer for each enemy; 
	int ghostframespeed = 5; //frames to wait before updating enemy animation 
	int skeletonFramespeed = 6;

    //chelnov and invisible man animations


	int playerAnimFrame = 0; 
	int playerAnimTimer = 0;  
	int playerFrameSpeed = 5;
	bool PlayerFacingRight = true;
	int playerDeathAnimTimer = 0;
	Sprite eSprite[nE]; //independent sprite for each enemy


	//initializing
	for (int i =0; i<nE; i++){
		eAnimFrame[i] = 0;
		eAnimTimer[i] = 0;

		if (eType[i] == 0)
			eSprite[i].setTexture(GhostAnimationsTexture);
        else if (eType[i] == 1){
            eSprite[i].setTexture(SkeletonAnimationsTexture);
        }
        else if (eType[i]==2){
            eSprite[i].setTexture(ChelnovAnimationsTexture);
        }
        else if (eType[i]==3){
            eSprite[i].setTexture(InvAnimationsTexture);
        }
	}

	//initializing powerUps Arrays

	const int max_PU = 5;
	float puX[max_PU];
	float puY[max_PU];
	int puType[max_PU];
	bool puActive[max_PU];
	
	for (int i = 0; i <max_PU; i++){
		puActive[i] = false;
	}

    static bool eKeypressed = false;
    static bool rKeypressed = false;
    bool playerDead = false;
    bool crouching = false;
    int deathAnimationTimer = 0;
    const int deathAnimationDuration = 90;

    // Slope slipping variables
	bool is_on_slope = false;
	char current_slope_type = ' ';  // 'U' for up slope, 'D' for down slope
	float slope_slide_speed = 3.0f;  // Speed of automatic sliding on slopes
	bool keys_disabled_on_slope = false;  // Lock input while sliding

    Event ev;
	//main loop
	//in sfml, Event is a class represeting any event that can happen 

	bool UP_button = false;

	while (window.isOpen())  //game loop
	{

		while (window.pollEvent(ev))
		{
			if (ev.type == Event::Closed) 
			{
				window.close();
			}

            if (Keyboard::isKeyPressed(Keyboard::Escape)){
                lvlMusic.stop();
                for (int i = 0;i<screen_height_cells; i++){
                    delete [] lvl[i];
                }
                delete[] lvl;
                return 'Q';
            }
		}

        // if (playerDead){
        //     deathAnimationTimer++;

        //     window.clear();

        //     display_level_2(window, lvl, bgTex, bgSprite, blockTexture, blockSprite, slopeUpSprite, slopeDownSprite, 
        //     screen_height_cells, screen_width_cells, cell_size);
        //     displaytheHUD(window, L2lifecount, player_score, 2, font);

        // //     PlayerAnimation(player_x, player_y, velocityY, playerAnimTimer, playerAnimFrame, 
        // //     playerFrameSpeed, *currentPlayerSprite, onGround, PlayerFacingRight, false, false, 
        // // PlayerHeight, PlayerWidth, false, false, true);
        // // window.draw(*currentPlayerSprite);

        // for (int i =0; i<nE; i++){
        //     if (eState[i]==0 || eState[i] == 4 || !enemy_active[i]) continue;
        //     // EnemAnimation(i, eType, eState, eSpeed, eX, eY, eAnimFrame, eAnimTimer, ghostframespeed,
        //     // skeletonFramespeed, isProjectile, eSprite, eOnGround, eWidth, eHeight, Enemy_Scale);
        //     window.draw(eSprite[i]);        
        //     }

        // window.display();

    //     if (deathAnimationTimer >=deathAnimationDuration){
    //         lvlMusic.stop();
    //         for (int i = 0; i<screen_height_cells; i++){
    //             delete[] lvl[i];
    //         }

    //         delete[] lvl;
    //         return 'L';
    //     }
    //     continue;
    // }

    	bool PlayerMovingLeft = Keyboard::isKeyPressed(Keyboard::Left);
		bool PlayerMovingRight = Keyboard::isKeyPressed(Keyboard::Right);
		crouching = Keyboard::isKeyPressed(Keyboard::Down);
		damageCoolDownTimer++;



		// Check for slope logic
		check_and_handle_slope(lvl, player_x, player_y, PlayerHeight, PlayerWidth, cell_size, 
		                        is_on_slope, current_slope_type, slope_slide_speed, keys_disabled_on_slope);

		// Only process keyboard input if not on a slope or if on upward slope where player is allowed to climb
		if (!keys_disabled_on_slope) {
			if (Keyboard::isKeyPressed(Keyboard::Right)){
				offset_x = player_x + player_speed;

				// Check tiles at the right edge of the player
				int top_right_row = (int)(player_y/cell_size);
				int top_right_col = (int)((offset_x+PlayerWidth-1)/cell_size);
				int mid_right_row = (int)((player_y+PlayerHeight/2)/cell_size);
				int mid_right_col = (int)((offset_x+PlayerWidth-1)/cell_size);
				int bottom_right_row = (int)((player_y+PlayerHeight-1)/cell_size);
				int bottom_right_col = (int)((offset_x+PlayerWidth-1)/cell_size);
				
				// Bounds checking to prevent segmentation faults
				if (top_right_row < 0) top_right_row = 0;
				if (top_right_row >= 14) top_right_row = 13;
				if (mid_right_row < 0) mid_right_row = 0;
				if (mid_right_row >= 14) mid_right_row = 13;
				if (bottom_right_row < 0) bottom_right_row = 0;
				if (bottom_right_row >= 14) bottom_right_row = 13;
				if (top_right_col < 0) top_right_col = 0;
				if (top_right_col >= 18) top_right_col = 17;
				if (mid_right_col < 0) mid_right_col = 0;
				if (mid_right_col >= 18) mid_right_col = 17;
				if (bottom_right_col < 0) bottom_right_col = 0;
				if (bottom_right_col >= 18) bottom_right_col = 17;
				
				char top_right = lvl[top_right_row][top_right_col];
				char right_mid = lvl[mid_right_row][mid_right_col];
				char bottom_right = lvl[bottom_right_row][bottom_right_col];

				bool blocked = false;
				
				// Check if trying to enter a slope tile, always allow it as slope function handles positioning
				if (top_right == 'U' || top_right == 'D' || right_mid == 'U' || right_mid == 'D' || bottom_right == 'U' || bottom_right == 'D') {
					blocked = false;
				}
				
				// Checking for solid wall collisions
				if (!blocked && (top_right == '#' || right_mid == '#' || bottom_right == '#')) {
					// Checking if these '#' blocks are part of slope structure ie filler blocks
					bool part_of_slope = false;
					
					// Checking all surrounding cells for slope tiles (above, below, left, right)
					if (top_right == '#') {
						if (top_right_row > 0 && (lvl[top_right_row - 1][top_right_col] == 'U' || lvl[top_right_row - 1][top_right_col] == 'D')) part_of_slope = true;
						if (top_right_row < 13 && (lvl[top_right_row + 1][top_right_col] == 'U' || lvl[top_right_row + 1][top_right_col] == 'D')) part_of_slope = true;
						if (top_right_col > 0 && (lvl[top_right_row][top_right_col - 1] == 'U' || lvl[top_right_row][top_right_col - 1] == 'D')) part_of_slope = true;
						if (top_right_col < 17 && (lvl[top_right_row][top_right_col + 1] == 'U' || lvl[top_right_row][top_right_col + 1] == 'D')) part_of_slope = true;
					}
					if (right_mid == '#') {
						if (mid_right_row > 0 && (lvl[mid_right_row - 1][mid_right_col] == 'U' || lvl[mid_right_row - 1][mid_right_col] == 'D')) part_of_slope = true;
						if (mid_right_row < 13 && (lvl[mid_right_row + 1][mid_right_col] == 'U' || lvl[mid_right_row + 1][mid_right_col] == 'D')) part_of_slope = true;
						if (mid_right_col > 0 && (lvl[mid_right_row][mid_right_col - 1] == 'U' || lvl[mid_right_row][mid_right_col - 1] == 'D')) part_of_slope = true;
						if (mid_right_col < 17 && (lvl[mid_right_row][mid_right_col + 1] == 'U' || lvl[mid_right_row][mid_right_col + 1] == 'D')) part_of_slope = true;
					}
					if (bottom_right == '#') {
						if (bottom_right_row > 0 && (lvl[bottom_right_row - 1][bottom_right_col] == 'U' || lvl[bottom_right_row - 1][bottom_right_col] == 'D')) part_of_slope = true;
						if (bottom_right_row < 13 && (lvl[bottom_right_row + 1][bottom_right_col] == 'U' || lvl[bottom_right_row + 1][bottom_right_col] == 'D')) part_of_slope = true;
						if (bottom_right_col > 0 && (lvl[bottom_right_row][bottom_right_col - 1] == 'U' || lvl[bottom_right_row][bottom_right_col - 1] == 'D')) part_of_slope = true;
						if (bottom_right_col < 17 && (lvl[bottom_right_row][bottom_right_col + 1] == 'U' || lvl[bottom_right_row][bottom_right_col + 1] == 'D')) part_of_slope = true;
					}
					
					// If these are slope fill blocks, allow movement as player will be repositioned by slope function
					// Otherwise, it's a real wall
					if (!part_of_slope) {
						blocked = true;  // Real wall collision
					}
				}

				if (!blocked) {
					player_x = offset_x;
				}
			}

			if (Keyboard::isKeyPressed(Keyboard::Left)){
				offset_x = player_x - player_speed;
				
				// tiles at the left edge of the player		
				int top_left_row = (int)(player_y/cell_size);
				int top_left_col = (int)(offset_x/cell_size);
				int mid_left_row = (int)((player_y+PlayerHeight/2)/cell_size);
				int mid_left_col = (int)(offset_x/cell_size);
				int bottom_left_row = (int)((player_y+PlayerHeight-1)/cell_size);
				int bottom_left_col = (int)(offset_x/cell_size);
				
				// Bounds checking to prevent segmentation faults
				if (top_left_row < 0) top_left_row = 0;
				if (top_left_row >= 14) top_left_row = 13;
				if (mid_left_row < 0) mid_left_row = 0;
				if (mid_left_row >= 14) mid_left_row = 13;
				if (bottom_left_row < 0) bottom_left_row = 0;
				if (bottom_left_row >= 14) bottom_left_row = 13;
				if (top_left_col < 0) top_left_col = 0;
				if (top_left_col >= 18) top_left_col = 17;
				if (mid_left_col < 0) mid_left_col = 0;
				if (mid_left_col >= 18) mid_left_col = 17;
				if (bottom_left_col < 0) bottom_left_col = 0;
				if (bottom_left_col >= 18) bottom_left_col = 17;
				
				char top_left = lvl[top_left_row][top_left_col];
				char left_mid = lvl[mid_left_row][mid_left_col];
				char bottom_left = lvl[bottom_left_row][bottom_left_col];

				bool blocked = false;
				
				// Check if trying to enter a slope tile
				if (top_left == 'U' || top_left == 'D' || left_mid == 'U' || left_mid == 'D' || bottom_left == 'U' || bottom_left == 'D') {
					blocked = false;
				}
				
				//solid wall collisions
				if (!blocked && (top_left == '#' || left_mid == '#' || bottom_left == '#')) {
					// Check for filler blocks
					bool part_of_slope = false;
					
					//  surrounding cells for slope tiles 
					if (top_left == '#') {
						if (top_left_row > 0 && (lvl[top_left_row - 1][top_left_col] == 'U' || lvl[top_left_row - 1][top_left_col] == 'D')) part_of_slope = true;
						if (top_left_row < 13 && (lvl[top_left_row + 1][top_left_col] == 'U' || lvl[top_left_row + 1][top_left_col] == 'D')) part_of_slope = true;
						if (top_left_col > 0 && (lvl[top_left_row][top_left_col - 1] == 'U' || lvl[top_left_row][top_left_col - 1] == 'D')) part_of_slope = true;
						if (top_left_col < 17 && (lvl[top_left_row][top_left_col + 1] == 'U' || lvl[top_left_row][top_left_col + 1] == 'D')) part_of_slope = true;
					}
					if (left_mid == '#') {
						if (mid_left_row > 0 && (lvl[mid_left_row - 1][mid_left_col] == 'U' || lvl[mid_left_row - 1][mid_left_col] == 'D')) part_of_slope = true;
						if (mid_left_row < 13 && (lvl[mid_left_row + 1][mid_left_col] == 'U' || lvl[mid_left_row + 1][mid_left_col] == 'D')) part_of_slope = true;
						if (mid_left_col > 0 && (lvl[mid_left_row][mid_left_col - 1] == 'U' || lvl[mid_left_row][mid_left_col - 1] == 'D')) part_of_slope = true;
						if (mid_left_col < 17 && (lvl[mid_left_row][mid_left_col + 1] == 'U' || lvl[mid_left_row][mid_left_col + 1] == 'D')) part_of_slope = true;
					}
					if (bottom_left == '#') {
						if (bottom_left_row > 0 && (lvl[bottom_left_row - 1][bottom_left_col] == 'U' || lvl[bottom_left_row - 1][bottom_left_col] == 'D')) part_of_slope = true;
						if (bottom_left_row < 13 && (lvl[bottom_left_row + 1][bottom_left_col] == 'U' || lvl[bottom_left_row + 1][bottom_left_col] == 'D')) part_of_slope = true;
						if (bottom_left_col > 0 && (lvl[bottom_left_row][bottom_left_col - 1] == 'U' || lvl[bottom_left_row][bottom_left_col - 1] == 'D')) part_of_slope = true;
						if (bottom_left_col < 17 && (lvl[bottom_left_row][bottom_left_col + 1] == 'U' || lvl[bottom_left_row][bottom_left_col + 1] == 'D')) part_of_slope = true;
					}
					
					if (!part_of_slope) {
						blocked = true; 
					}
				}

				if (!blocked) {
					player_x = offset_x;
				}
			}
		}
		
		// Calling slope function again after all movement to ensure Y position is correct
		check_and_handle_slope(lvl, player_x, player_y, PlayerHeight, PlayerWidth, cell_size, 
		                        is_on_slope, current_slope_type, slope_slide_speed, keys_disabled_on_slope);

		
		if ((Keyboard::isKeyPressed(Keyboard::Up))&& onGround && !up_button){

			velocityY =  jumpStrength;
			up_button = true;

		}

		if (!Keyboard::isKeyPressed(Keyboard::Up)){
			up_button = false;
		}


		//need to confirm if we need a downward input or not
		bool dropInput = Keyboard::isKeyPressed(Keyboard::Down);

        //update projectiles

        for (int i =0; i<nE; i++){
            if(isProjectile[i]){
                movementofProjectile(lvl, i, eX, eY, eWidth, eHeight, isProjectile, 
                ProjectileVx, ProjectileVy, ProjectileState, cell_size, gravity, screen_width_cells, screen_height_cells, ProjectilelifeTimer, eState, eType,
            puX, puY, puType, puActive, max_PU);

            }
        }

        //projectile enemy collision

        for (int i = 0; i<nE; i++){
			if (isProjectile[i]){

				checkingProjectileEnemyCollision(i, ProjectileVx, ProjectileVy, isProjectile, ProjectileState, ProjectilelifeTimer, eState, eType, eX,  eY,  eWidth, 
				eHeight,  player_score, L2Combo, nE);
			}
		}

		// LEVEL SPECIFIC Enemy Movement Loop
		

		if (spawnClock.getElapsedTime().asSeconds() >= spawn_interval && current_e_index < nE) {
		    enemy_active[current_e_index] = true;
		    current_e_index++;
		    spawnClock.restart();
		}
		
		// Enemy movement for Level 2
		for (int i = 0; i < nE; i++){
			if (!enemy_active[i] || eState[i] != 1 || eX[i] <= 0)   // skips un-spawned, non-alive, or captured enemies
			continue;
			
			if (eType[i] == 0 || eType[i] == 3) {
				// Ghost, Invisible Man - simple horizontal movement
				float enemy_offset_x = 0;
			    ghost_horizontal_motion_2(lvl, cell_size, enemy_offset_x, eSpeed[i], eHeight[i], eWidth[i], eX[i], eY[i]);
				
				// Invisible Man teleportation
				if (eType[i] == 3) {
					eTeleportTimer[i]--;  // Countdown every frame
					
					if (eTeleportTimer[i] <= 0) {
						// Find all valid spawn positions
						const int MAX_SpawnPos_size = 200;
						int valid_rows[MAX_SpawnPos_size];
						int valid_cols[MAX_SpawnPos_size];
						int valid_SpawnPts_size = 0;
						
						scan_valid_SpawnPts(lvl, valid_rows, valid_cols, valid_SpawnPts_size, screen_height_cells, screen_width_cells);
						
						if (valid_SpawnPts_size > 0) {
							// Pick random valid position
							int random_index = rand() % valid_SpawnPts_size;
							eX[i] = valid_cols[random_index] * cell_size;
							eY[i] = valid_rows[random_index] * cell_size;
							
							// Reset timer with new random cooldown (3-6 seconds)
							eTeleportTimer[i] = 180 + rand() % 180;
						}
					}
				}
			}
		
			else if (eType[i] == 1) {
				// Skeleton
				float skeleton_offset_x = 0;
				skeleton_horizontal_motion_2(lvl, cell_size, skeleton_offset_x, eSpeed[i], eHeight[i], eWidth[i], eX[i], eY[i]);
				float skel_offset_y = 0;
				player_gravity_vertical_collisions_2(lvl, skel_offset_y, eVelocityY[i], eOnGround[i], gravity, terminal_Velocity, 
					eX[i], eY[i], cell_size, eHeight[i], eWidth[i], dropInput);
				skeleton_jump_decision_2(lvl, eSpeed[i], eVelocityY[i], eOnGround[i], eX[i], eY[i], cell_size, screen_height_cells, screen_width_cells, eJumpCooldown[i]);
				
				// Slope handling for smooth sliding
				bool enemy_on_slope = false;
				char enemy_slope_type = ' ';
				bool enemy_keys_disabled = false;
				check_and_handle_slope(lvl, eX[i], eY[i], eHeight[i], eWidth[i], cell_size, 
				                       enemy_on_slope, enemy_slope_type, 3.5f, enemy_keys_disabled);
			}
			else if (eType[i] == 2) {
				// Chelnov
				float chelnov_offset_x = 0;
				ghost_horizontal_motion_2(lvl, cell_size, chelnov_offset_x, eSpeed[i], eHeight[i], eWidth[i], eX[i], eY[i]);
				float chelnov_offset_y = 0;
				player_gravity_vertical_collisions_2(lvl, chelnov_offset_y, eVelocityY[i], eOnGround[i], gravity, terminal_Velocity, 
					eX[i], eY[i], cell_size, eHeight[i], eWidth[i], dropInput);
				chelnov_jump_decision(lvl, eSpeed[i], eVelocityY[i], eOnGround[i], eX[i], eY[i], player_x, player_y, cell_size, screen_height_cells, screen_width_cells, eJumpCooldown[i], i);

				// Chelnov fire ball, every 4 sec= 240 frames)
				chelnov_FireTimer[i]++;
				if (chelnov_FireTimer[i] >= 240) {
					chelnov_shoot_fireball(eX[i], eY[i], player_x, fireball_X, fireball_Y, 
						fireball_SpeedX, fireball_Active, MAX_FIREBALLS);
					chelnov_FireTimer[i] = 0; // Reset timer
				}
				
				// Slope handling for smooth sliding
				bool enemy_on_slope = false;
				char enemy_slope_type = ' ';
				bool enemy_keys_disabled = false;
				check_and_handle_slope(lvl, eX[i], eY[i], eHeight[i], eWidth[i], cell_size, 
				                       enemy_on_slope, enemy_slope_type, 3.5f, enemy_keys_disabled);
			}
		
		

        if (CheckCollision(player_x, player_y, PlayerHeight, PlayerWidth, eX[i], eY[i], eWidth[i], eHeight[i])){
					if (damageCoolDownTimer>60){
						L2lifecount--;
						damageCoolDownTimer = 0;
                        DamagePenalty(player_score, L2Combo);
                        L2NoDamage = false;
					}
					
					if (L2lifecount <= 0){
						playerDead = true;
						deathAnimationTimer = 0;
                        DeathPenalty(player_score, L2Combo);
                        totalScore = player_score;
						lvlMusic.stop();

					}
					else{ //respawn
						player_x = 500;
					    player_y = 6*64; 
					}
					break;
                }
            }

        //Vaccum controls

		VaccumUp = false;
		VaccumDown = false;
		VaccumRight = false;
		VaccumLeft = false;
		bool Spacepressed = false;

		if (Keyboard::isKeyPressed(Keyboard::W)){
			VaccumUp = true;
			lastUp = true;
			lastDown = lastRight = lastLeft = false;
		} 
		if (Keyboard::isKeyPressed(Keyboard::A)){
			VaccumLeft = true;
			lastLeft = true;
			lastUp = lastDown = lastRight = false;
		} 
		if (Keyboard::isKeyPressed(Keyboard::S)){
			VaccumDown = true;
			lastDown = true;
			lastUp = lastRight = lastLeft = false;
		} 
		if (Keyboard::isKeyPressed(Keyboard::D)) {
			VaccumRight = true;
			lastRight = true;
			lastUp = lastDown = lastLeft = false;
			
		}

		Spacepressed = false;
		if (Keyboard::isKeyPressed(Keyboard::Space)) Spacepressed = true;

		if (!Spacepressed){
			//resetting all enemies that were only stunned and then left before pulling


			for (int i = 0; i<nE; i++){
				if (eState[i] == 2){ //if enemy was stunned and now space is not being pressed
					eState[i] = 1; //setting that enemy's state back to alive rather than stunned
					eStuntimer[i] = 0;
					// Pulling[i] = false;
				

				if (eType[i]==0 || eType[i]==3){
					eSpeed[i] = (eSpeed[i]>=0)? 2.5f :-2.5f;
				}

				else if (eType[i] == 1){
					eSpeed[i] = (eSpeed[i] >=0)? 4.0f: -4.0f;
				}
                else if (eType[i] == 2){
					eSpeed[i] = (eSpeed[i] >=0)? 3.0f: -3.0f;
				}

			}
		}
	}
	//vacuum stun 
		if (Spacepressed){
			VacuumdetectPowerup(player_x, player_y, puX, puY, puActive, max_PU,
vaccumrange, VaccumUp, VaccumDown, VaccumRight, VaccumLeft, true, vaccum_width_factor); //since space is pressed, pulling is true

			
			for(int i = 0; i<nE; i++){

				if ((eState[i]==0)||(eState[i]==4)||!enemy_active[i]) continue; //if dead or captured, skip that iteration

				bool already_processing = (eState[i]==2 || eState[i]==3); //the enemy was already stunned or pulled
				bool has_more_space = (captured_count < vacuum_cap);

				bool in_range = detectedByVacuum(vaccumrange, player_x, player_y, PlayerHeight, PlayerWidth, 
	 				eY[i],  eX[i],  eHeight[i], eWidth[i]);

				bool in_direction = inVaccumDirection( VaccumUp,  VaccumDown,  VaccumRight, VaccumLeft,
	 				player_x, player_y,  eX[i],  eY[i], vaccum_width_factor);

			
				if (has_more_space || already_processing)
				{
				
					if (in_range && in_direction){//and is in range and direction of vacuum
					//stunning the enemy
						if (eState[i]==1){ //if enemy is normal

							eState[i] = 2;
							eStuntimer[i] = 0;
							eSpeed[i] = 0;
				}

					else if (eState[i]==2){//if stunned then increasing its stun time
						eStuntimer[i]++;

						if (eStuntimer[i] >= stunPeriod){ //if stun duration is completed
							eState[i] = 3;// state of being pulled
						}
				}
			
			}
		}
	}
}

//now for the enemies that were stunned for 1 sec and are to be pulled
	for (int i = 0; i<nE; i++){
		if (eState[i] == 3){

					float PlayerCenterX = player_x + PlayerWidth/2;
					float PlayerCenterY = player_y + PlayerHeight/2;
					float EnemyCenterX = eX[i] + eWidth[i]/2;
					float EnemyCenterY = eY[i] + eHeight[i]/2;

					float d_X = PlayerCenterX - EnemyCenterX;
					float d_Y = PlayerCenterY - EnemyCenterY;
					float dist = sqrt(d_X*d_X + d_Y*d_Y);

					if (dist>30){

						//if create the pull speeds in the form of d_X * vaccum pull speed, it would start almost teleporting for greater d_X values;
						//dividing dx and dy by distances normalizes these vectors into a unit vector; so they come between -1 and 1 after this. 
						// and are later scaled according to the size of the speed;
						// e.g. dx_distance - -0.7 * vac speed = the speed you need per frame to be applied to enemies x pos
						// this can ensure that that pull speed were applying is balanced out between x and y 
						float x_pull = (d_X/dist)*vaccum_pull_speed;
						float y_pull = (d_Y/dist)*vaccum_pull_speed;

						eX[i] += x_pull;
						eY[i] += y_pull;
					}

					else{//enemy is close enough to be captured

						if (captured_count < vacuum_cap){
							CapturedEnemies[captured_count] = i;
							captured_count++; //after storing the index of the captured enemy, increasing the capture count; 
							//by doing this, captured_count can act both as an size of this array and in next line come back to its actual count which is one more than what in array size

							eState[i] = 4; //captured state
							eX[i] = -1000; eY[i] = -1000;
							eStuntimer[i] = 0;
							// captured_count++;
                            CapturePoints(player_score, eType[i]);
						}

						else{
							eState[i] = 1;
							eStuntimer[i]= 0;

							if (eType[i] == 0||eType[i]==3){
								eSpeed[i] = (eSpeed[i] > 0)? 2.5f: -2.5f;
							}

							else if (eType[i] ==1){
								eSpeed[i] = (eSpeed[i] > 0)? 4.0f: -4.0f;
							}

                            else if (eType[i] ==2){
								eSpeed[i] = (eSpeed[i] > 0)? 3.0f: -3.0f;
							}


						}
			}

	}
}
	
	//Shooting inputs

	if (Keyboard::isKeyPressed(Keyboard::E)){
		if (!eKeypressed){ //to shoot once per press only
			//function call
			shootSingleEnemy( captured_count,  CapturedEnemies,  ProjectileVx, 
			ProjectileVy, isProjectile, ProjectileState,  eState, eX,  eY,  player_x,  player_y, 
			PlayerWidth,  PlayerHeight,  lastUp, lastDown,  lastLeft,  lastRight );

			eKeypressed = true; 
		}
		
	}

	else{
			eKeypressed = false;// if the key was already true, now we set it to false so that it can by utilized to run the ftn in next loop
		}

	if (Keyboard::isKeyPressed(Keyboard::R)){
		if (!rKeypressed){
			
			shootMultipleEnemies(captured_count,  CapturedEnemies,  ProjectileVx, 
			ProjectileVy, isProjectile, ProjectileState,  eState, eX,  eY,  player_x,  player_y, 
			PlayerWidth,  PlayerHeight,  lastUp, lastDown,  lastLeft,  lastRight );

			rKeypressed = true;
		}
		
	}

	else{
			rKeypressed = false;
		}

        PowerupGravity(lvl, puX, puY, puActive, max_PU, cell_size, screen_height_cells, screen_width_cells);

		window.clear();
		
		//All Functions
		display_level_2(window, lvl, bgTex, bgSprite, blockTexture, blockSprite, slopeUpSprite, slopeDownSprite, screen_height_cells, screen_width_cells, cell_size);
        displaytheHUD(window, L2lifecount, player_score, 2, font);

        if(!is_on_slope){
            player_gravity_vertical_collisions_2(lvl,offset_y,velocityY,onGround,gravity,terminal_Velocity, 
			player_x, player_y, cell_size, PlayerHeight, PlayerWidth, crouching);
        }
		

		// animating and drawing the player
// 		PlayerAnimation(player_x, player_y, velocityY, playerAnimTimer, playerAnimFrame, playerFrameSpeed, 
// *currentPlayerSprite, onGround, PlayerFacingRight, PlayerMovingLeft, PlayerMovingRight, PlayerHeight, PlayerWidth, Spacepressed, crouching, playerDead);
        currentPlayerSprite->setPosition(player_x, player_y);
        currentPlayerSprite->setScale(2.0f, 2.0f);
		window.draw(*currentPlayerSprite);


		//drawing the power ups

		for (int i = 0;i<max_PU; i++){
			if (puActive[i]){
				
				if (puType[i]==0){
					shoeSprite.setPosition(puX[i], puY[i]);
					shoeSprite.setScale(3.0f, 3.0f);
					window.draw(shoeSprite);
				} 
				else if (puType[i]==1){
					gunSprite.setPosition(puX[i], puY[i]);
					gunSprite.setScale(3.0f, 3.0f);
					window.draw(gunSprite);
				}
				else if (puType[i]==2){
					cellSprite.setPosition(puX[i], puY[i]);
					cellSprite.setScale(3.0f, 3.0f);
					window.draw(cellSprite);
				} 
				else if (puType[i]==3){
					starSprite.setPosition(puX[i], puY[i]);
					starSprite.setScale(3.0f, 3.0f);
					window.draw(starSprite);
				}

				if (CheckCollision(player_x, player_y, PlayerHeight, PlayerWidth, puX[i], puY[i], 64, 64)){
					puActive[i] = false;//deactivate the powerUp

                    applyPowerUp(puType[i], player_speed, vaccumrange, vaccum_width_factor, L2lifecount);
				}
			}
		}

        // // Drawing the player
		// PlayerS.setPosition(player_x, player_y);
		// window.draw(PlayerS);

		//drawing the enemies

        for (int i = 0; i < nE; i++){
        if (eState[i]==4 || !enemy_active[i]) continue;

        float adjusted_y = adjusting_Ypos_for_ramps(lvl, eX[i], eY[i], 64, 64, cell_size, screen_height_cells);

        if (eType[i] == 0){
            GhostAnimationsSprite.setPosition(eX[i], adjusted_y);
            window.draw(GhostAnimationsSprite);
        }
        else if (eType[i] == 1){
            SkeletonAnimationsSprite.setPosition(eX[i], adjusted_y);
            window.draw(SkeletonAnimationsSprite);
        }
        else if (eType[i] == 2){
            ChelnovAnimationsSprite.setPosition(eX[i], adjusted_y);
            window.draw(ChelnovAnimationsSprite);
        }
        else if (eType[i] == 3){
            InvAnimationsSprite.setPosition(eX[i], adjusted_y);
            window.draw(InvAnimationsSprite);
        }
	}
         // Update and draw fireballs
		update_fireballs(fireball_X, fireball_Y, fireball_SpeedX, fireball_Active, MAX_FIREBALLS, screen_x);
		
		for (int i = 0; i < MAX_FIREBALLS; i++) {
			if (fireball_Active[i]) {
				FireBallSprite.setPosition(fireball_X[i], fireball_Y[i]);
				window.draw(FireBallSprite);
			}
		}

         window.display();


		bool alldead = true;
		for (int i = 0; i<nE; i++){
			if (eState[i] ==1 || eState[i] ==2 || eState[i] ==3){
				alldead = false;
				break;
			}
		}

		if (alldead){
            float timeTaken = levelClock.getElapsedTime().asSeconds();
            LevelClearBonus(player_score, 2, timeTaken, L2NoDamage);
            totalScore = player_score;

			lvlMusic.stop();

			for (int i = 0; i<screen_height_cells; i++){
				delete[] lvl[i];
			}
			delete[] lvl;
			
			return 'W'; //level completed with a Win
		} 

        //presing escape to close
		if (Keyboard::isKeyPressed(Keyboard::Escape))
		{
			window.close();
		}

	}

	lvlMusic.stop();
	for (int i = 0; i<screen_height_cells; i++){
				delete[] lvl[i];
			}
		delete[] lvl;
		return 'W'; //level completed   

}

//////////////////////////
//Phase 2 functions
///////////////////////////

void addEnemyToVacuum(int*&arr, int& count, int enemyIndex){
	int*newArr = new int[count+1]; //new array of size +1

	for (int i = 0; i<count; i++){
		newArr[i] = arr[i];
	}

	newArr[count] = enemyIndex;

	if (arr !=nullptr){
		delete[] arr;
	}

	arr = newArr;
	count++;
}

int removeEnemyFromVacuum(int*& arr, int& count){

	if (count<=0) return -1;

	int enemyIndex = arr[count-1]; //last in first out stack 

	if (count ==1){
		delete[] arr;
		arr = nullptr;
		count = 0;
		return enemyIndex;
	}

	int* newArr = new int[count-1];

	for (int i = 0; i<count-1; i++){
		newArr[i] = arr[i];
	}

return 0;
}


char Phase2(RenderWindow& window, int PlayerCharacter){


    const int phase2_r = 21;
    const int phase2_c = 27;
	const int phase2_cell_size = 42;

	const float spriteScale = (float)phase2_cell_size / 64.0f;


	//loading the sprites
	Texture bgTex; 
	Sprite bgSprite;
	Texture blockTexture;
	Sprite blockSprite; 

	bgTex.loadFromFile("Assets/Sprites/world3.png");
	bgSprite.setTexture(bgTex);
	bgSprite.setPosition(0,0);

	blockTexture.loadFromFile("Assets/Sprites/block1.png"); 
	blockSprite.setTexture(blockTexture);

	Texture cloudTex; Sprite cloudSpr;
	cloudTex.loadFromFile("Assets/Sprites/block1.png");
	cloudSpr.setTexture(cloudTex);
	cloudSpr.setScale(spriteScale, spriteScale);

	Texture greenPlayerAnimationsTexture;
	Sprite greenPlayerAnimationsSprite;
	greenPlayerAnimationsTexture.loadFromFile("Assets/Sprites/greenplayerss.png");
	greenPlayerAnimationsSprite.setTexture(greenPlayerAnimationsTexture);

	Texture yellowPlayerAnimationsTexture;
	Sprite yellowPlayerAnimationsSprite;
	yellowPlayerAnimationsTexture.loadFromFile("Assets/Sprites/yellowplayerss.png");
	yellowPlayerAnimationsSprite.setTexture(yellowPlayerAnimationsTexture);

	// Font font;
    // if(!font.loadFromFile("arial.TTF")){
    //     //using default if not found
    // }

	Sprite* currentPlayerSprite;
	if (PlayerCharacter == 2){
		currentPlayerSprite = &greenPlayerAnimationsSprite;
	}

	else {
		currentPlayerSprite = &yellowPlayerAnimationsSprite;
	}

	currentPlayerSprite->setScale(spriteScale, spriteScale);

	//memory allocation

	char** lvl = new char*[phase2_r];
	for(int i = 0; i<phase2_r; i++){
		lvl[i] = new char[phase2_c];

		for (int j =0; j<phase2_c; j++){
			//to create borders
			if (i==0 || i == phase2_r - 1 || j ==0 || j == phase2_c - 1)
				lvl[i][j] = '#';
				else lvl[i][j] = ' ';
			
		}
	}

	//hardcoding platforms 
	for (int j =5; j<15; j++) {
		lvl[15][j] = '#'; //floor
	}
	for (int j =2; j<8; j++) {
		lvl[10][j] = '#'; //left platform
	}
	for (int j =18; j<24; j++) {
		lvl[10][j] = '#'; //right platform
	}

	int* capturedEnemies = NULL; int capturecount = 0;

	float gunAngle = 0.0f; const float PI = 3.14159;
	float cloudX = 100; float cloudY= 100;

	bool cloudMovingDown = true;
	Clock enemySpawnClock;

	float player_x = 5* phase2_cell_size;
	float player_y = 10* phase2_cell_size;
	float player_speed = 5.0f;


    //Music initialisation
	Music lvlMusic; //object lvlMusic of class Music; same thing
	lvlMusic.openFromFile("Assets/Sounds/level3.mp3");
	lvlMusic.setVolume(30);
	lvlMusic.play();
	lvlMusic.setLoop(true);

	while(window.isOpen()){
		Event ev;

		while(window.pollEvent(ev)){
			if (ev.type == Event::Closed) window.close();
		}

		if (Keyboard::isKeyPressed(Keyboard::Escape)){

			if (capturedEnemies) delete[] capturedEnemies;
			for (int i =0; i<phase2_r; i++){
				delete[] lvl[i];
			}

			delete[] lvl;
			return 'Q';
		}

		bool W = Keyboard::isKeyPressed(Keyboard::W);
		bool A = Keyboard::isKeyPressed(Keyboard::A);
		bool S = Keyboard::isKeyPressed(Keyboard::S);
		bool D = Keyboard::isKeyPressed(Keyboard::D);

		if (D && !W && !S) gunAngle = 0.0f;
		if (D && W) gunAngle = 315.0f;
		if (W && !A && !D) gunAngle = 270.0f;
		if (W&&A) gunAngle= 225.0f;
		if(A && !W && !S) gunAngle = 180.0f;
		if(A && S) gunAngle = 135.0f;
		if (S &&  !A && !D) gunAngle = 90.0f;
		if (S && D ) gunAngle = 45.0f;

		if(cloudMovingDown){
			cloudY +=2.0f;

			if (cloudY>500) cloudMovingDown = false;
		} 
		else{
			cloudY -= 2.0f;
			if (cloudY<100) cloudMovingDown = true;
		}

		if (enemySpawnClock.getElapsedTime().asSeconds() > 3){
			enemySpawnClock.restart();
		}
		if (Keyboard::isKeyPressed(Keyboard::E)){

			int enemyIndex = removeEnemyFromVacuum(capturedEnemies, capturecount);

			if (enemyIndex != -1){

				float rad = gunAngle * PI/180.0f;
				float projectileSpeed = 15.0f;
			}
		}


		if (Keyboard::isKeyPressed(Keyboard::Left)) player_x -= player_speed;
		if (Keyboard::isKeyPressed(Keyboard::Right)) player_x += player_speed;

		window.clear();
		window.draw(bgSprite);

		for (int i = 0 ; i<phase2_r; i++){
			for (int j = 0; i<phase2_c; j++){
				if (lvl[i][j]=='#'){
					blockSprite.setPosition(j*phase2_cell_size, i*phase2_cell_size);
					window.draw(blockSprite);
				}
			}
		}

		cloudSpr.setPosition(cloudX, cloudY);
		window.draw(cloudSpr);

		currentPlayerSprite->setPosition(player_x, player_y);

		window.draw(*currentPlayerSprite);

		window.display();

	}

	return 'W';
}



int main()
{
	srand(time(0)); //seed for rand function in terms of time
								//size in x and y	name of window		allows resizing of window
	RenderWindow window(VideoMode(screen_x, screen_y), "Tumble-POP", Style::Resize);
	window.setVerticalSyncEnabled(true); // sync my rendering with monitor refresh to reduce flicker 
	window.setFramerateLimit(60); //cap the frame rate at 60

	Texture HomePageTexture;
	Sprite HomePageSprite;
	HomePageTexture.loadFromFile("Assets/Sprites/HomeScreen.png");
	HomePageSprite.setTexture(HomePageTexture);

	bool homeScreenDone = false;
	bool enterPressed = false;

	// bool playerDead = false;
	bool crouching = false;
	
	int game_state = 0; // 0 for home screen, 1 for main menu, 2 for game

    int Player_lifecount; int Combo; bool NoDamage;

	while(window.isOpen() && !homeScreenDone){
		Event ev;
		while(window.pollEvent(ev)){
			if (ev.type == Event::Closed) window.close();
		}

		bool EnterNowPressed = Keyboard::isKeyPressed(Keyboard::Enter);

			if (EnterNowPressed && !enterPressed){
				enterPressed = true;
			}

			if (!EnterNowPressed && enterPressed){
				homeScreenDone = true; //move to menue
			}

			window.clear();
			window.draw(HomePageSprite);
			window.display();
		}

		Texture MenuTexture;
		Sprite MenuSprite;
		MenuTexture.loadFromFile("Assets/Sprites/MainMenu.png");
		MenuSprite.setTexture(MenuTexture);

		int PlayerCharacter = 1; //1 for yellow character and 2 for green
		bool menuDone = false;
		enterPressed = false;

		while (window.isOpen() && !menuDone){
			Event ev;
			while(window.pollEvent(ev)){
				if (ev.type == Event::Closed) window.close();
			}
			if (Keyboard::isKeyPressed(Keyboard::Num1) || (Keyboard::isKeyPressed(Keyboard::Numpad1))){
				PlayerCharacter = 1; //Yellow tumblepoper
			}
			if (Keyboard::isKeyPressed(Keyboard::Num2) || (Keyboard::isKeyPressed(Keyboard::Numpad2))){
				PlayerCharacter = 2; //Green tumblepoper
			}

			bool enterNow = Keyboard::isKeyPressed(Keyboard::Enter);

			if (enterNow && !enterPressed){
				enterPressed = true;
			}
			if (!enterNow && enterPressed){
				menuDone = true;
			}

			window.clear();
			window.draw(MenuSprite);
			window.display();
		}

    int totalScore = 0;

	char status = level1(window, PlayerCharacter, totalScore, Player_lifecount, Combo, NoDamage);

	if (status == 'W'){
		char result2 = level2(window, PlayerCharacter, totalScore, Player_lifecount, Combo, NoDamage);

        if (result2  == 'W'){
            char result3 = Phase2(window, PlayerCharacter);
        

        if (result3 == 'W'){
            cout<<"Game Finished"; return 0;
        }
    }
	}


return 0;
		
}