/* sglib/renderer/TErender/model3_cluster.c: the points of a model that can be moved by "clusters" (faces: each cluster shifts a set of
   points by its weight). The PS2 did the sums on its vector unit; here, as on the PC, this file does them, into a buffer of its own.
   The two static ones take their pointers in registers. */
#include "sg_terender.h"
#include "gamemain.h"           /* DemoPlayFlag, GetDemoID */
#include "ev_3ldk0.h"           /* PEEPDOOR_EILEEN_RICHARD */

typedef struct DefaultClusterNode { short x, y, z; } DefaultClusterNode;              /* a point at rest, in sixteenths */
typedef struct ClusterElement { short x, y, z, index; } ClusterElement;               /* how far one cluster moves the point `index` */
typedef struct Cluster { u32 n_nodes; u32 element_offset; } Cluster;                  /* element_offset: from the model's start */

static sgVec4 cluster_node_buffer[4096];      /* 0xb67498; the prototype has no such buffer */

// XBOX 0x0002dba0 PC 0x004273f0
static void TransferDefaultClusterNodes(Model *model)
{
    int n_cluster_nodes = model->n_cluster_nodes;

    float (*cluster_nodes)[4] = model3_junk.cluster_nodes;
    DefaultClusterNode *default_cluster_nodes = (DefaultClusterNode *)((char *)model + model->cluster_nodes_offset);
    int i;

    for (i = 0; i < n_cluster_nodes; i++) {
        cluster_nodes[i][0] = default_cluster_nodes[i].x * 0.0625f;
        cluster_nodes[i][1] = default_cluster_nodes[i].y * 0.0625f;
        cluster_nodes[i][2] = default_cluster_nodes[i].z * 0.0625f;
    }
}

// XBOX 0x0002dd20 PC 0x00427460
static void ApplyCluster(Model *model, Cluster *cluster, float weight)
{
    float (*cluster_nodes)[4] = model3_junk.cluster_nodes;
    int n_nodes = cluster->n_nodes;
    ClusterElement *elements = (ClusterElement *)((char *)model + cluster->element_offset);
    int i;

    for (i = 0; i < n_nodes; i++) {
        int index = elements[i].index;
        cluster_nodes[index][0] += elements[i].x * weight * 0.0625f;
        cluster_nodes[index][1] += elements[i].y * weight * 0.0625f;
        cluster_nodes[index][2] += elements[i].z * weight * 0.0625f;
    }
}

// XBOX 0x0002df40 PC 0x00427660
void Model3UpdateClusters(Model *model, ModelWork *work)
{
    int n_cluster_nodes = model->n_cluster_nodes;
    Cluster *clusters;
    int n_clusters;
    int i;
    float weight;

    if (n_cluster_nodes == 0) return;
    model3_junk.cluster_nodes = cluster_node_buffer;
    TransferDefaultClusterNodes(model);
    /* only the Xbox: in this demo no cluster moves anything; every model keeps the points it has at rest */
    if (DemoPlayFlag() && GetDemoID() == PEEPDOOR_EILEEN_RICHARD) return;
    clusters = (Cluster *)((char *)model + model->clusters_offset);
    n_clusters = model->n_clusters;
    for (i = 0; i < n_clusters; i++) {
        weight = work->cluster_weights[i];
        if (weight != 0.0f) ApplyCluster(model, &clusters[i], weight);
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
