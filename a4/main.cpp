
#include <string>
#include <iostream>
#include <stdexcept>
#include "classes.h"

using namespace std;


int main(int argc, char* const argv[]){

    // Create the index
    LinearHashIndex hashIndex("EmployeeIndex");
    hashIndex.createFromFile("Employee.csv");


    // TODO: You'll receive employee IDs as arguments, process them to retrieve the record, or display a message if not found. 
    if (argc > 1)
    {
        for (int i = 1; i < argc; i++)
            hashIndex.findAndPrintEmployee(atoi(argv[i]));
        return 0;
    }

    // Prompt user if no command line input
    string input;
    int id;
    int quit = 0;
    while (!quit)
    {
        cout << "Enter employee ID number to search for, or \"quit\" to quit:\n";
        getline(cin, input);
        stringstream str_stream(input); // string stream to test int versus string

        // int
        if (str_stream >> id)
            hashIndex.findAndPrintEmployee(id);
        // "quit"
        else if (input == "quit")
        {
            quit = 1;
            cout << "Have a nice day!" << endl;
        }
        // invalid
        else
            cout << "\"" << input << "\" is not a valid input, please try again." << endl;
    }
    return 0;
}

