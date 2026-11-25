/*

    Copyright (c) Arnaud BANNIER, Nicolas BODIN and Matthieu LE BERRE.
    Licensed under the MIT License.
    See LICENSE.md in the project root for license information.
*/

#include "settings.h"
#include "graph/graph.h"
#include "graph/shortest_path.h"
#include "graph/tsp.h"

Graph* create_sousgraph(Graph* graph, int* tab, int n, int** predecessors_matrix)
{
    Graph* sousGraph = Graph_create(n);
    float* distances = (float*)calloc(Graph_getVertexCount(graph), sizeof(float));
    for (int i = 0; i < n; i++)
    {

        Graph_dijkstra(graph, tab[i], -1, predecessors_matrix[i], distances);
        for (int j = 0; j < n; j++)
        {
            if (i != j)
            {
                Graph_setArc(sousGraph, i, j, distances[tab[j]]);
            }
        }
    }
    free(distances);
    return sousGraph;
}



char** split_by_symbol(char* full_path, char symbol, int* count)
{
    int len = strlen(full_path);
    *count = 1;
    for (int i = 0; i < len; i++)
    {
        if (full_path[i] == symbol && full_path[i + 1] == '\0') continue;
        if (full_path[i] == symbol) (*count)++;
    }

    char** result = (char**)calloc(*count, sizeof(char*));
    for (int i = 0; i < *count; i++)
        result[i] = (char*)calloc(len + 1, sizeof(char));

    int idx = 0, j = 0;

    for (int i = 0; i < len; i++)
    {
        if (full_path[i] == symbol)
        {
            result[idx][j] = '\0';
            j = 0;
            idx++;
        }
        else
        {
            result[idx][j] = full_path[i];
            j++;
        }
    }
    return result;
}


void write_geojson(char* full_path)
{
    FILE* file = fopen(ROOT_PATH"/test/output.geojson", "w");
    assert(file);

    int slash_count;
    char** slash_split = split_by_symbol(full_path, '/', &slash_count);

    int* point_counts = (int*)calloc(slash_count, sizeof(int));
    char*** point_split = (char***)calloc(slash_count, sizeof(char**));
    for (int i = 0; i < slash_count; i++)
        point_split[i] = split_by_symbol(slash_split[i], ';', &point_counts[i]);

    fprintf(file, "{\n");
    fprintf(file, "    \"type\": \"FeatureCollection\",\n");
    fprintf(file, "    \"features\": [\n");

    for (int i = 0; i < slash_count; i++)
    {
        if (i > 0) fprintf(file, ",\n");

        fprintf(file, "        {\n");
        fprintf(file, "            \"type\": \"Feature\",\n");
        fprintf(file, "            \"properties\": {\n");
        fprintf(file, "                \"_umap_options\": {\n");
        fprintf(file, "                    \"color\": \"#2196F3\",\n");
        fprintf(file, "                    \"weight\": 6,\n");
        if (point_counts[i] == 1)
            fprintf(file, "                    \"iconClass\": \"Drop\",\n");
        fprintf(file, "                    \"showLabel\": null\n");
        fprintf(file, "                },\n");
        fprintf(file, "                \"name\": \"Path %d\"\n", i);
        fprintf(file, "            },\n");
        fprintf(file, "            \"geometry\": {\n");

        if (point_counts[i] == 1)
        {
            float lon, lat;
            sscanf(point_split[i][0], "[%f,%f]", &lon, &lat);
            fprintf(file, "                \"type\": \"Point\",\n");
            fprintf(file, "                \"coordinates\": [%.6f,%.6f]\n", lon, lat);
        }
        else
        {
            fprintf(file, "                \"type\": \"LineString\",\n");
            fprintf(file, "                \"coordinates\": [\n");

            for (int j = 0; j < point_counts[i]; j++)
            {
                float lon, lat;
                if (sscanf(point_split[i][j], "[%f,%f]", &lon, &lat) == 2)
                {
                    if (j > 0) fprintf(file, ",\n");
                    fprintf(file, "                    [%.6f,%.6f]", lon, lat);
                }
            }
            fprintf(file, "\n                ]\n");
        }

        fprintf(file, "            }\n");
        fprintf(file, "        }");
    }

    fprintf(file, "\n    ]\n");
    fprintf(file, "}\n");

    for (int i = 0; i < slash_count; i++)
    {
        for (int j = 0; j < point_counts[i]; j++)
            free(point_split[i][j]);
        free(point_split[i]);
        free(slash_split[i]);
    }
    free(point_split);
    free(point_counts);
    free(slash_split);
    fclose(file);
}

int path_matrix(Graph* graph, char* interfile, int* pointlist, int n)
{

    FILE* filegps = fopen(interfile, "r");
    int filecount;
    fscanf(filegps, "%d", &filecount);

    float** arcmatrix = (float**)calloc(filecount, sizeof(float*));
    for (int i = 0; i < filecount; i++)
        arcmatrix[i] = (float*)calloc(2, sizeof(float));
    for (int i = 0; i < filecount; i++)
        fscanf(filegps, "%f %f", &arcmatrix[i][0], &arcmatrix[i][1]);
    fclose(filegps);

    float** pathmatrix = (float**)calloc(n, sizeof(float*));
    for (int i = 0; i < n; i++)
        pathmatrix[i] = (float*)calloc(n, sizeof(float));

    size_t full_path_size = 1000;
    char* full_path = (char*)calloc(full_path_size, sizeof(char));
    full_path[0] = '\0';

    int* predecessors = (int*)calloc(graph->vertexCount, sizeof(int));
    float* distances = (float*)calloc(graph->vertexCount, sizeof(float));
    int* listnoeud = (int*)calloc(graph->vertexCount + 1, sizeof(int));

    for (int i = 0; i < n; i++)
    {
        char pt[64];
        sprintf(pt, "[%.6f,%.6f]", arcmatrix[pointlist[i]][0], arcmatrix[pointlist[i]][1]);

        size_t needed = strlen(full_path) + strlen(pt) + 2;
        if (needed > full_path_size)
        {
            full_path_size = needed * 2;
            full_path = (char*)realloc(full_path, full_path_size);
        }
        strcat(full_path, pt);
        strcat(full_path, "/");

        for (int k = 0; k < graph->vertexCount; k++)
            predecessors[k] = -1;
        Graph_dijkstra(graph, pointlist[i], -1, predecessors, distances);

        for (int j = 0; j < n; j++)
        {
            if (i == j)
            {
                pathmatrix[i][j] = 0.0;
                continue;
            }

            pathmatrix[i][j] = distances[pointlist[j]];

            int cpt = 0;
            int current = pointlist[j];
            while (current != pointlist[i] && current != -1 && cpt < graph->vertexCount)
            {
                listnoeud[cpt++] = current;
                current = predecessors[current];
            }
            if (current == pointlist[i] && cpt <= graph->vertexCount)
                listnoeud[cpt++] = pointlist[i];
            if (cpt == 0) continue;

            char* path = (char*)calloc(cpt * 32, sizeof(char));
            path[0] = '\0';
            for (int k = cpt - 1; k >= 0; k--)
            {
                int node = listnoeud[k];
                char point[64];
                sprintf(point, "[%.6f,%.6f]", arcmatrix[node][0], arcmatrix[node][1]);
                strcat(path, point);
                if (k > 0) strcat(path, ";");
            }

            needed = strlen(full_path) + strlen(path) + 2;
            if (needed > full_path_size)
            {
                full_path_size = needed * 2;
                full_path = (char*)realloc(full_path, full_path_size);
            }
            strcat(full_path, path);
            strcat(full_path, "/");
            free(path);
        }
    }

    free(predecessors);
    free(distances);
    free(listnoeud);

    write_geojson(full_path);
    free(full_path);

    for (int i = 0; i < n; i++)
    {
        for (int j = 0; j < n; j++)
            printf("%d %d %.1f\n", i, j, pathmatrix[i][j]);
        free(pathmatrix[i]);
    }
    free(pathmatrix);

    for (int i = 0; i < filecount; i++)
        free(arcmatrix[i]);
    free(arcmatrix);
    free(pointlist);

    return 0;
}

void glouton(Graph* graph, char* interfile, int* tab, int n)
{
    FILE* filegps = fopen(interfile, "r");
    int filecount;
    fscanf(filegps, "%d", &filecount);

    float** arcmatrix = (float**)calloc(filecount, sizeof(float*));
    for (int i = 0; i < filecount; i++)
        arcmatrix[i] = (float*)calloc(2, sizeof(float));
    for (int i = 0; i < filecount; i++)
        fscanf(filegps, "%f %f", &arcmatrix[i][0], &arcmatrix[i][1]);
    fclose(filegps);

    int** predecessors_matrix = (int**)calloc(n, sizeof(int*));
    for (int i = 0; i < n; i++)
        predecessors_matrix[i] = (int*)calloc(Graph_getVertexCount(graph), sizeof(int));

    Graph* subgraph = create_sousgraph(graph, tab, n, predecessors_matrix);
    //Path* path = Graph_tspFromHeuristic(subgraph, 0);

    Path* path = Graph_tspFromACO(subgraph, 0, 200, 60, 2.0f, 3.0f, 0.1f, 2.0f);

    Path_print(path);

    ListIntNode* sentinelle = &path->list->sentinel;
    ListIntNode* current = sentinelle->next;

    size_t path_str_size = 4096;
    char* path_str = (char*)calloc(path_str_size, sizeof(char));
    path_str[0] = '\0';

    while (current != sentinelle->prev)
    {
        char point[64], trajet[64];
        int* tab_point = (int*)calloc(Graph_getVertexCount(graph), sizeof(int));
        int cpt = 0, last;
        int curr = tab[current->value];

        if (current->next == sentinelle)
        {
            last = tab[sentinelle->next->value];
        }
        else
        {
            last = tab[current->next->value];
        }

        sprintf(point, "[%.6f,%.6f]/", arcmatrix[tab[current->value]][0], arcmatrix[tab[current->value]][1]);
        strcat(path_str, point);
        int index_matrice = current->value;

        while (curr != last && last >= 0)
        {
            tab_point[cpt++] = last;
            last = predecessors_matrix[index_matrice][last];
        }

        if (last >= 0)
        {
            tab_point[cpt++] = last;
        }

        for (int i = cpt - 1; i >= 0; i--)
        {
            char p[64];
            sprintf(p, "[%.6f,%.6f]", arcmatrix[tab_point[i]][0], arcmatrix[tab_point[i]][1]);

            size_t needed = strlen(path_str) + strlen(p) + 2;
            if (needed > path_str_size)
            {
                path_str_size = needed * 2;
                char* temp = (char*)realloc(path_str, path_str_size);
                if (temp)
                {
                    path_str = temp;
                }
            }

            strcat(path_str, p);
            if (i > 0)
            {
                strcat(path_str, ";");
            }
            else
            {
                strcat(path_str, "/");
            }
        }

        free(tab_point);
        current = current->next;
    }

    write_geojson(path_str);

    Graph_destroy(subgraph);
    Path_destroy(path);

    for (int i = 0; i < n; i++)
        free(predecessors_matrix[i]);
    free(predecessors_matrix);
    free(path_str);

    for (int i = 0; i < filecount; i++)
        free(arcmatrix[i]);
    free(arcmatrix);

    return;
}

int main()
{
    FILE* file = fopen(ROOT_PATH"/test/4_tsp_aco/input4.txt", "r");
    assert(file);
    int n;
    char graphfile[256], interfile[256];
    fscanf(file, "%s %s", graphfile, interfile);
    fscanf(file, "%d", &n);
    int* tab = (int*)calloc(n, sizeof(int));
    for (int i = 0; i < n; i++)
    {
        fscanf(file, "%d", &tab[i]);
    }
    fclose(file);
    Graph* graph = Graph_load(graphfile);
    const int vertexCount = Graph_getVertexCount(graph);
    printf("Vertex count : %d\n", vertexCount);
    //path_matrix(graph, interfile, tab, n);
    glouton(graph, interfile, tab, n);
    free(tab);
    Graph_destroy(graph);
    graph = NULL;
    return EXIT_SUCCESS;
}
