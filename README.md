# School Management System in C

A menu-driven console application that manages teachers, students, attendance,
notices, fees and salaries. It has separate logins for Admin, Teacher and Student,
and saves data in binary files.

## Features

**Admin**
- Add, view, update and delete teachers and students
- Approve or reject signup requests
- Take and view attendance
- Post and view notices
- View fees and salaries with totals

**Teacher**
- Take and view class attendance
- Post and view notices
- View salary

**Student**
- View attendance with percentage
- View notices, class and fee details

## C Concepts Used
Structures, enums, arrays, pointers, functions, string handling,
binary file handling and input validation.

## How to Run

    gcc -std=c99 -Wall -Wextra school_management.c -o school
    ./school

On Windows, run `school.exe`. The first run asks you to create the admin account.

## Limitations
- Password hashing is a simple learning example and is not secure
- Typed passwords are visible on screen
- Limited to 500 users, 20,000 attendance entries and 200 notices
- Supports one user at a time
