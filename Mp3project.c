#include<stdio.h>
#include<string.h>
#include<stdlib.h>
typedef struct 
{
    char tag[5];  
    int size;  //size of frames data
    char flag[3];
    char data[1024];

}song;

int convert_size(unsigned char *bytes,int ver)
{
    int size=0;
    if(ver==3)
    {
        size = ((bytes[0] & 0xFF)<<24) | ((bytes[1] & 0xFF)<<16) | ((bytes[2] & 0xFF)<<8) | (bytes[3] & 0xFF);
    }
    else if(ver==4)
    {
        size = ((bytes[0] & 0x7F)<<21) | ((bytes[1] & 0x7F)<<14) | ((bytes[2] & 0x7F)<<7) | (bytes[3] & 0x7F);
    }
    return size;
}

void read_flags(song *s,FILE *fptr)
{
    fread(s->flag,1,2,fptr);
}
void read_size(song *s,FILE *fptr,int ver)
{
    unsigned char buff[4];
    fread(buff,1,4,fptr);
    s->size=convert_size(buff,ver);
}
void read_tag(song *s,FILE *fptr)
{
    fread(s->tag,1,4,fptr);
    s->tag[4]='\0';
}
void read_data(song *s,FILE *fptr)
{
    if(s->size > 0 && s->size < 1024)
    {
        fread(s->data,1,s->size,fptr);
        s->data[s->size]='\0';
    }
    else
    {
        s->data[0]='\0';
        fseek(fptr,s->size,SEEK_CUR);
    }

}

void print_frame(song *s)
{
    if(s->size==0)
       return ;
    unsigned char encoding = s->data[0];   //encoding byte 
    char *text=s->data+1;  //data starting byte

    if(strcmp(s->tag,"COMM")==0)
    {
        text+=5;
        /*while(*text!='\0' && (text-s->data)<s->size)
        {
            text++;
        }
        text++;*/
    }
    if(encoding == 0x00)   //UTF-8
    {
        printf(" %s\n",text);
    }
    else if(encoding == 0x03)
    {
        printf(" %s\n",text);
    }
    else if(encoding == 0x01 || encoding == 0x02)   //UTF-16
    {
        int start=0;
        if(s->size>3 && (unsigned char)text[0] == 0xFF && (unsigned char)text[1]==0xFE)
           start=2;
        for(int i=start;i<s->size-1;i+=2)
        {
            if(text[i]!=0 && text[i]<128)
               printf("%c",text[i]);
        }
        printf("\n");
    }
}

void write_size(unsigned char *size_bytes,int size,unsigned char ver)
{
    if(ver==3)
    {
        size_bytes[0]=(size>>24) & 0xFF;
        size_bytes[1]=(size>>16) & 0xFF;
        size_bytes[2]=(size>>8) & 0xFF;
        size_bytes[3]=size & 0xFF;
    }
    else if(ver==4)
    {
        size_bytes[0]=(size>>21) & 0x7F;
        size_bytes[1]=(size>>14) & 0x7F;
        size_bytes[2]=(size>>7) & 0x7F;
        size_bytes[3]=size & 0x7F;
    }

}

void view_mp3(const char *filename)
{
    FILE *fptr=fopen(filename,"rb");
    if(!fptr)
    {
        printf("FILE NOT FOUND\n");
        return ;
    }
    printf("-----------MP3 Tag Viewer------------\n");

    /*char *str=filename;
    char *dotpos=NULL;
    int found=0;
    for(int i=0;str[i]!='\0';i++)
    {
        if(str[i]=='.')
        {
            found=1;
            dotpos=&str[i];
        }
    }
    if(strcmp(dotpos,".mp3")!=0)
    {
        printf("This is not file\n");
        return 0;
    }*/
    char header[3];
    fread(header,1,3,fptr);
    if(strncmp(header,"ID3",3)!=0)
    {
        printf("ID3 TAG NOT FOUND\n");
        fclose(fptr);
        return ;
    }
    unsigned char ver;
    fread(&ver,1,1,fptr);    //one byte of version 03 or 04
    fseek(fptr,2,SEEK_CUR);   //skips flag and revision byte

    unsigned char size_bytes[4];
    fread(size_bytes,1,4,fptr);
    int tag_size=convert_size(size_bytes,ver);  //size of everything after header

    long int pos=ftell(fptr);
    song s;

    while(ftell(fptr) < pos+tag_size)
    {
        read_tag(&s,fptr);
        if(s.tag[0]==0)
           break;  //end of frames
        read_size(&s,fptr,ver);
        read_flags(&s,fptr);
        read_data(&s,fptr);
        if(strcmp(s.tag,"TIT2")==0)printf("Title--> ");
        else if(strcmp(s.tag,"TALB")==0)printf("Album--> ");
        else if(strcmp(s.tag,"TPE1")==0)printf("Artist--> ");
        else if(strcmp(s.tag,"TYER")==0 || strcmp(s.tag,"TDRC")==0)printf("Year--> ");
        else if(strcmp(s.tag,"TCON")==0)printf("Genre--> ");
        else if(strcmp(s.tag,"COMM")==0)printf("Comment--> ");
        else continue;
        print_frame(&s);
    }
    fclose(fptr);
    printf("============================\n");

}

void edit_mp3(char *filename,char *option,char *new,song *s)
{
    char ch;
    if(strcmp(option,"-t")==0)  ch='t';
    else if(strcmp(option,"-a")==0)  ch='a';
    else if(strcmp(option,"-r")==0)  ch='r';
    else if(strcmp(option,"-g")==0)  ch='g';
    else if(strcmp(option,"-y")==0)  ch='y';
    else if(strcmp(option,"-c")==0)  ch='c';
    else
    {
        printf("Invalid edit option\n");
        return;
    }
    FILE *fp1=fopen(filename,"rb");
    if(!fp1)
    {
        printf("File opening error\n");
        return ;
    }
    char buff[3];
    fread(buff,1,3,fp1);
    if(strncmp(buff,"ID3",3)!=0)
    {
        printf("Invalid MP3 file\n");
        fclose(fp1);
        return;
    }
    unsigned char ver,rev,flag;
    fread(&ver,1,1,fp1);
    fread(&rev,1,1,fp1);
    fread(&flag,1,1,fp1);

    unsigned char size_bytes[4];
    fread(size_bytes,1,4,fp1);
    int tag_size=convert_size(size_bytes,ver);

    FILE *fp2=fopen("temp.mp3","wb+");
    if(!fp2)
    {
        printf("File creation error\n");
        fclose(fp1);
        return ;
    }

    unsigned char header[10];
    fseek(fp1,0,SEEK_SET);
    fread(header,1,10,fp1);
    fwrite(header,1,10,fp2);

    long int start_pos = ftell(fp1);
    int newlen = strlen(new);

    while(ftell(fp1)<(start_pos+tag_size))
    {
        read_tag(s,fp1);
        if(s->tag[0]==0)
           break;
        read_size(s,fp1,ver);
        read_flags(s,fp1);
        long data_start=ftell(fp1);
        int match=0;
        if(ch=='t'  && strcmp(s->tag,"TIT2")==0)  match=1;
        else if(ch=='a'  &&  strcmp(s->tag,"TALB")==0)  match=1;
        else if(ch=='r'  &&  strcmp(s->tag,"TPE1")==0)  match=1;
        else if(ch=='g'  &&  strcmp(s->tag,"TCON")==0)  match=1;
        else if(ch=='y'  &&  strcmp(s->tag,"TYER")==0)  match=1;
        else if(ch=='c'  &&  strcmp(s->tag,"COMM")==0)  match=1;

        if(match)
        {
            fwrite(s->tag,1,4,fp2);
            int newsize=newlen+1;
            unsigned char newsizebytes[4];
            write_size(newsizebytes,newsize,ver);
            fwrite(newsizebytes,1,4,fp2);
            fwrite(&(s->flag[0]),1,1,fp2);
            fwrite(&(s->flag[1]),1,1,fp2);

            unsigned char encoding = 0x00;
            fwrite(&encoding,1,1,fp2);
            fwrite(new,1,newlen,fp2);

            fseek(fp1,s->size,SEEK_CUR);  //skip old data

        }
        else
        {
            fseek(fp1,data_start-10,SEEK_SET);
            unsigned char *framedata = (unsigned char *)malloc(10+s->size);
            fread(framedata,1,10+s->size,fp1);
            fwrite(framedata,1,10+s->size,fp2);
            free(framedata);
        }
    }
    unsigned char buffer[4096];
    size_t bytesread;
    while((bytesread=fread(buffer,1,sizeof(buffer),fp1))>0)
    {
        fwrite(buffer,1,bytesread,fp2);
    }
    fclose(fp1);
    fclose(fp2);
    printf("Tag edited successfully\n");
    remove(filename);
    rename("temp.mp3", filename);

}
void get_help(char *argv)
{
    printf("--------------------MAIN MENU-----------------------------------\n");
    printf("1.VIEW\n2.EDIT\n3.HELP\n");
    printf("-----------------------VIEW SYNTAX-------------------------------\n");
    printf("./a.out -v <filename.mp3>\n");
    printf("------------------------EDIT SYNTAX--------------------------------\n");
    printf("./a.out -e <filename.mp3> <-edittag> <newname>\n");
    printf("-------------------------HELP SYNTAX-------------------------------\n");
    printf("./a.out -h\n");
}
int main(int argc,char *argv[])
{
    song s;
    if(argc<2)
    {
        printf("Insufficient ARGS go to help\n");
        get_help(argv[0]);
    }
    else if(argc==3 && strcmp(argv[1],"-v")==0)
    {
        view_mp3(argv[2]);

    }
    else if(argc==5 && strcmp(argv[1],"-e")==0)
    {
        edit_mp3(argv[2],argv[3],argv[4],&s);
    }
    else if(strcmp(argv[1],"-h")==0)
    {
        get_help(argv[0]);
    }
    else
    {
        printf("Invalid arguements.....TRY AGAIN.......\n");
        get_help(argv[0]);
    }
    return 0;
}

