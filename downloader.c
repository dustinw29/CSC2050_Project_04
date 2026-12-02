#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>

// Separate the filename, URL, and timeout
void parse_line(char *line, char **filename, char **url,
                char **timeout)
{
    *filename = line;
    *url = NULL;
    *timeout = NULL;

    for (int i = 0; line[i] != '\0'; i++)
    {
        if (line[i] == ' ')
        {
            line[i] = '\0';

            if (*url == NULL)
            {
                *url = &line[i + 1];
            }
            else
            {
                *timeout = &line[i + 1];
            }
        }
        else if (line[i] == '\n')
        {
            line[i] = '\0';
        }
    }
}

// Download a file using curl
void download(char *filename, char *url, char *timeout)
{
    if (timeout != NULL)
    {
        execlp("curl", "curl", "-m", timeout,
               "-o", filename, "-s", url, NULL);
    }
    else
    {
        execlp("curl", "curl", "-o", filename,
               "-s", url, NULL);
    }
}

int main(int argc, char *argv[])
{
    // Check command-line arguments
    if (argc != 3)
    {
        printf("Usage: %s filename max_processes\n", argv[0]);
        return 1;
    }

    // Convert maximum processes to an integer
    char *end;
    int max_processes = strtol(argv[2], &end, 10);

    // Check for a positive integer
    if (*end != '\0' || max_processes <= 0)
    {
        printf("Maximum processes must be a positive integer.\n");
        return 1;
    }

    // Open the file
    FILE *file = fopen(argv[1], "r");

    if (file == NULL)
    {
        perror("Error opening file");
        return 1;
    }

    char *line = NULL;
    size_t len = 0;
    int line_number = 0;
    int active_processes = 0;
    int result = 0;

    // Read each line
    while (getline(&line, &len, file) != -1)
    {
        line_number++;

        char *filename;
        char *url;
        char *timeout;

        // Separate download information
        parse_line(line, &filename, &url, &timeout);

        // Check for missing information
        if (url == NULL || *url == '\0' || *filename == '\0')
        {
            printf("Invalid download on line #%d\n", line_number);
            continue;
        }

        // Wait if the process limit is reached
        if (active_processes == max_processes)
        {
            if (wait(NULL) == -1)
            {
                perror("Wait failed");
                result = 1;
                break;
            }

            active_processes--;
        }

        // Create a child process
        pid_t pid = fork();

        if (pid < 0)
        {
            perror("Fork failed");
            result = 1;
            break;
        }
        else if (pid == 0)
        {
            download(filename, url, timeout);

            // Handle failed exec
            perror("Exec failed");
            free(line);
            exit(1);
        }
        else
        {
            // Print and track child process
            printf("process %d processing line #%d\n",
                   pid, line_number);

            active_processes++;
        }
    }

    // Reap remaining child processes
    while (active_processes > 0)
    {
        if (wait(NULL) == -1)
        {
            perror("Wait failed");
            result = 1;
            break;
        }

        active_processes--;
    }

    // Clean up memory and close file
    free(line);
    fclose(file);

    return result;
}
