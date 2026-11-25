/*
    Copyright (c) Arnaud BANNIER, Nicolas BODIN and Matthieu LE BERRE.
    Licensed under the MIT License.
    See LICENSE.md in the project root for license information.
*/

#include "tsp.h"
#include "../utils/list_int.h"

Path* Graph_tspFromHeuristic(Graph* self, int station)
{
    Path* path = Path_create(station);
    int prev = station, tournee = station;
    bool* explored = (bool*)calloc(self->vertexCount, sizeof(bool));
    explored[station] = true;
    float totalDistance = 0.0f;
    for (int i = 1; i < self->vertexCount; i++)
    {
        float minDist = INFINITY;
        int next = -1;
        ArcList* arc = Graph_getArcList(self, tournee);
        while (arc != NULL)
        {
            if (!explored[arc->target] && arc->weight < minDist)
            {
                minDist = arc->weight;
                next = arc->target;
            }
            arc = arc->next;
        }
        explored[next] = true;
        ListInt_insertLast(path->list, next);
        totalDistance += minDist;
        tournee = next;
    }
    ListInt_insertLast(path->list, station);
    totalDistance += *Graph_getArc(self, tournee, station);
    path->distance = totalDistance;
    free(explored);
    return path;
}

float* Graph_acoGetProbabilities(
    Graph* distances, Graph* pheromones, int start, bool* explored,
    float alpha, float beta)
{
    float* probabilities = (float*)calloc(distances->vertexCount, sizeof(float));
    for (int i = 0; i < distances->vertexCount; i++)
    {
        if (!explored[i])
        {
            float* pheromone = Graph_getArc(pheromones, start, i);
            float* distance = Graph_getArc(distances, start, i);
            if (pheromone && distance && *distance > 0.0f)
            {
                probabilities[i] = powf(*pheromone, alpha) * powf(1.0f / *distance, beta);
            }
        }
    }
    return probabilities;
}

Path* Graph_acoConstructPath(
    Graph* distances, Graph* pheromones, int station,
    float alpha, float beta)
{
    Path* path = Path_create(station);
    int current = station;
    bool* explored = (bool*)calloc(distances->vertexCount, sizeof(bool));
    explored[station] = true;
    for (int i = 1; i < distances->vertexCount; i++)
    {
        float* probabilities = Graph_acoGetProbabilities(distances, pheromones, current, explored, alpha, beta);
        float total = 0.0f;
        for (int j = 0; j < distances->vertexCount; j++)
            total += probabilities[j];
        if (total > 0.0f)
            for (int j = 0; j < distances->vertexCount; j++)
                probabilities[j] /= total;
        float randVal = (float)rand() / RAND_MAX;
        float somme = 0.0f;
        int prochain_sommet = -1;
        for (int j = 0; j < distances->vertexCount; j++)
        {
            somme += probabilities[j];
            if (somme >= randVal)
            {
                prochain_sommet = j;
                break;
            }
        }
        if (prochain_sommet == -1 || explored[prochain_sommet])
        {
            for (int j = 0; j < distances->vertexCount; j++)
            {
                if (!explored[j])
                {
                    prochain_sommet = j;
                    break;
                }
            }
        }

        ListInt_insertLast(path->list, prochain_sommet);
        explored[prochain_sommet] = true;
        current = prochain_sommet;
        free(probabilities);
    }
    ListInt_insertLast(path->list, station);
    float dist = 0.0f;
    ListIntNode* node = path->list->sentinel.next;
    while (node->next != &path->list->sentinel)
    {
        float* arc = Graph_getArc(distances, node->value, node->next->value);
        if (arc) dist += *arc;
        node = node->next;
    }
    path->distance = dist;

    free(explored);
    return path;
}

void Graph_acoPheromoneUpdatePath(Graph* pheromones, Path* path, float q)
{
    if (path == NULL || path->distance == 0.0f || path->list == NULL) return;
    float delta = q / path->distance;
    for (ListIntNode* node = path->list->sentinel.next;
        node != NULL && node->next != NULL && node->next != &(path->list->sentinel);
        node = node->next)
    {
        int u = node->value;
        int v = node->next->value;
        float* pheromone = Graph_getArc(pheromones, u, v);
        if (pheromone) *pheromone += delta;
    }
}

void Graph_acoPheromoneGlobalUpdate(Graph* pheromones, float rho)
{
    for (int i = 0; i < pheromones->vertexCount; i++)
    {
        ArcList* arc = Graph_getArcList(pheromones, i);
        while (arc != NULL)
        {
            arc->weight *= (1.0f - rho);
            arc = arc->next;
        }
    }
}

Path* Graph_tspFromACO(
    Graph* distances, int station, int iterationCount, int antCount,
    float alpha, float beta, float rho, float q)
{
    Path* bestPath = NULL;
    Graph* pheromones = Graph_create(distances->vertexCount);
    Path** paths = (Path**)calloc(antCount, sizeof(Path*));
    for (int i = 0; i < pheromones->vertexCount; i++)
    {
        for (int j = 0; j < pheromones->vertexCount; j++)
        {
            if (i != j)
            {
                Graph_setArc(pheromones, i, j, 0.1f);
            }
        }
    }
    for (int iter = 0; iter < iterationCount; iter++)
    {
        for (int ant = 0; ant < antCount; ant++)
        {
            paths[ant] = Graph_acoConstructPath(distances, pheromones, station, alpha, beta);
            if (bestPath == NULL || paths[ant]->distance < bestPath->distance)
            {
                if (bestPath) Path_destroy(bestPath);
                bestPath = Path_create(station);
                ListInt_destroy(bestPath->list);
                bestPath->list = ListInt_copy(paths[ant]->list);
                bestPath->distance = paths[ant]->distance;
            }
        }
        Graph_acoPheromoneGlobalUpdate(pheromones, rho);
        for (int ant = 0; ant < antCount; ant++)
        {
            Graph_acoPheromoneUpdatePath(pheromones, paths[ant], q);
            Path_destroy(paths[ant]);
        }
    }
    free(paths);
    Graph_destroy(pheromones);
    return bestPath;
}
