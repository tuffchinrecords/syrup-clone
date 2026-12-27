// aucheck — finds an Audio Unit by type/subtype/manufacturer, loads the bundle,
// requests its Cocoa view and initialises it. Used by CI to verify that the
// built AU can actually be opened by a host such as Logic Pro.
//
// usage: aucheck <subtype 4cc> <manufacturer 4cc>

#include <AudioToolbox/AudioToolbox.h>
#include <AudioUnit/AudioUnit.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static OSType fourCC (const char* s)
{
    OSType value = 0;

    for (int i = 0; i < 4; ++i)
        value = (value << 8) | (unsigned char) (s[i] ? s[i] : ' ');

    return value;
}

int main (int argc, char** argv)
{
    if (argc < 3)
    {
        printf ("usage: aucheck <subtype> <manufacturer>\n");
        return 2;
    }

    AudioComponentDescription wanted;
    memset (&wanted, 0, sizeof (wanted));
    wanted.componentType = kAudioUnitType_Effect;
    wanted.componentSubType = fourCC (argv[1]);
    wanted.componentManufacturer = fourCC (argv[2]);

    // How many effect units does this machine see at all?
    AudioComponentDescription any = wanted;
    any.componentSubType = 0;
    any.componentManufacturer = 0;
    int visible = 0;
    AudioComponent cursor = NULL;

    while ((cursor = AudioComponentFindNext (cursor, &any)) != NULL)
        ++visible;

    printf ("aucheck: aufx components visible on this machine: %d\n", visible);

    AudioComponent component = AudioComponentFindNext (NULL, &wanted);

    if (component == NULL)
    {
        printf ("aucheck: NOT FOUND: '%s' '%s'\n", argv[1], argv[2]);
        return 1;
    }

    CFStringRef name = NULL;

    if (AudioComponentCopyName (component, &name) == noErr && name != NULL)
    {
        char buffer[512] = { 0 };
        CFStringGetCString (name, buffer, sizeof (buffer), kCFStringEncodingUTF8);
        printf ("aucheck: found component: %s\n", buffer);
        CFRelease (name);
    }

    UInt32 version = 0;
    AudioComponentGetVersion (component, &version);
    printf ("aucheck: component version: %u.%u.%u\n",
            (version >> 16) & 0xffff, (version >> 8) & 0xff, version & 0xff);

    AudioComponentInstance instance = NULL;
    OSStatus status = AudioComponentInstanceNew (component, &instance);

    if (status != noErr || instance == NULL)
    {
        printf ("aucheck: AudioComponentInstanceNew failed: %d\n", (int) status);
        return 1;
    }

    // Cocoa view (the editor Logic puts in a plug-in window)
    UInt32 viewSize = 0;

    if (AudioUnitGetPropertyInfo (instance, kAudioUnitProperty_CocoaUI,
                                  kAudioUnitScope_Global, 0, &viewSize, NULL) == noErr)
        printf ("aucheck: Cocoa UI present (%u bytes)\n", (unsigned) viewSize);
    else
        printf ("aucheck: no Cocoa UI reported\n");

    AudioStreamBasicDescription format;
    memset (&format, 0, sizeof (format));
    format.mSampleRate = 44100.0;
    format.mFormatID = kAudioFormatLinearPCM;
    format.mFormatFlags = kAudioFormatFlagIsFloat | kAudioFormatFlagIsPacked;
    format.mBitsPerChannel = 32;
    format.mChannelsPerFrame = 2;
    format.mFramesPerPacket = 1;
    format.mBytesPerFrame = 8;
    format.mBytesPerPacket = 8;

    AudioUnitSetProperty (instance, kAudioUnitProperty_StreamFormat,
                          kAudioUnitScope_Input, 0, &format, sizeof (format));
    AudioUnitSetProperty (instance, kAudioUnitProperty_StreamFormat,
                          kAudioUnitScope_Output, 0, &format, sizeof (format));

    UInt32 maxFrames = 512;
    AudioUnitSetProperty (instance, kAudioUnitProperty_MaximumFramesPerSlice,
                          kAudioUnitScope_Global, 0, &maxFrames, sizeof (maxFrames));

    status = AudioUnitInitialize (instance);
    printf ("aucheck: AudioUnitInitialize = %d\n", (int) status);

    AudioUnitUninitialize (instance);
    AudioComponentInstanceDispose (instance);

    if (status != noErr)
        return 1;

    printf ("aucheck: OK\n");
    return 0;
}
