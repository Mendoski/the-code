#include <iostream>
using namespace std;

int main()
{
  int speed = 10;
  int fuel = 50;
  speed = speed * 3;
  if (fuel > 40)
  {
    speed = speed + 10;
  }
  else
  {
    speed = speed - 20;
  }
  switch (fuel / 10)
  {
    case 5:  speed = speed + 5; break;
    case 4:  speed = speed - 5; break;
    default: speed = 0;         break;
  }
}

