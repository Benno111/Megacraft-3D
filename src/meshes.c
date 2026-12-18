#include "meshes.h"
#include <string.h>
/* Vertices viewed from outside, counterclockwise. */
static const int corners[6][4][3]={
 {{1,0,0},{1,1,0},{1,1,1},{1,0,1}},
 {{0,0,1},{0,1,1},{0,1,0},{0,0,0}},
 {{0,1,1},{1,1,1},{1,1,0},{0,1,0}},
 {{0,0,0},{1,0,0},{1,0,1},{0,0,1}},
 {{1,0,1},{1,1,1},{0,1,1},{0,0,1}},
 {{0,0,0},{0,1,0},{1,1,0},{1,0,0}}
};
static const int normal[6][3]={{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
static const unsigned char shade[]={220,180,255,140,205,190};
static const int order[]={0,1,2,0,2,3};
static uint8_t near(World*w,VoxelChunk*c,int x,int y,int z){
    if(y<0)return BASALT;
    if(y>=VOXEL_HEIGHT)return AIR;
    if(x>=0&&x<16&&z>=0&&z<16)return c->cells[VoxelIndex(x,y,z)];
    return VoxelGet(&w->vox,c->cx*16+x,y,c->cz*16+z);
}
static bool visible(uint8_t id,uint8_t neighbor){return id==WATER?neighbor==AIR:neighbor==AIR||neighbor==WATER;}
static void allocate(Mesh*m,int faces){
    if(!faces)return;
    m->vertexCount=faces*6;m->triangleCount=faces*2;
    m->vertices=MemAlloc((unsigned)m->vertexCount*3*sizeof(float));
    m->normals=MemAlloc((unsigned)m->vertexCount*3*sizeof(float));
    m->texcoords=MemAlloc((unsigned)m->vertexCount*2*sizeof(float));
    m->colors=MemAlloc((unsigned)m->vertexCount*4);
}
static void face(Mesh*m,int *v,int x,int y,int z,int f,uint8_t id){
    float u=((id-1)%16*16+.5f)/256.f, vv=((id-1)/16*16+.5f)/128.f;
    const float uv[4][2]={{0,1},{0,0},{1,0},{1,1}};
    for(int i=0;i<6;i++){
        int k=order[i],n=(*v)++;
        m->vertices[n*3]=x+corners[f][k][0];
        m->vertices[n*3+1]=y+corners[f][k][1];
        m->vertices[n*3+2]=z+corners[f][k][2];
        for(int a=0;a<3;a++)m->normals[n*3+a]=(float)normal[f][a];
        m->texcoords[n*2]=u+uv[k][0]*15/256.f;m->texcoords[n*2+1]=vv+uv[k][1]*15/128.f;
        for(int a=0;a<3;a++)m->colors[n*4+a]=shade[f];
        m->colors[n*4+3]=255;
    }
}
void ReleaseChunkMesh(ChunkMesh *m){
    if(m->solid.vertexCount)UnloadMesh(m->solid);
    if(m->water.vertexCount)UnloadMesh(m->water);
    memset(m,0,sizeof *m);
}
void RebuildChunkMesh(World*w,VoxelChunk*c,ChunkMesh*m){
    int count[2]={0},v[2]={0};
    ReleaseChunkMesh(m);
    for(int pass=0;pass<2;pass++){
      for(int y=0;y<VOXEL_HEIGHT;y++)for(int z=0;z<16;z++)for(int x=0;x<16;x++){
        uint8_t id=c->cells[VoxelIndex(x,y,z)];if(!id)continue;
        int layer=id==WATER;
        for(int f=0;f<6;f++)if(visible(id,near(w,c,x+normal[f][0],y+normal[f][1],z+normal[f][2]))){
            if(!pass)count[layer]++;
            else face(layer?&m->water:&m->solid,&v[layer],c->cx*16+x,y,c->cz*16+z,f,id);
        }
      }
      if(!pass){allocate(&m->solid,count[0]);allocate(&m->water,count[1]);}
    }
    if(m->solid.vertexCount)UploadMesh(&m->solid,false);
    if(m->water.vertexCount)UploadMesh(&m->water,false);
    c->dirty=false;
}
