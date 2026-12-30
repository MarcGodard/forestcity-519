import bpy,pickle,sys,numpy as np,time
# Blender 4.2 ships NumPy 1.24. Clothes made with NumPy 2 use the new module name.
if int(np.__version__.split('.')[0]) < 2:
    sys.modules['numpy._core.multiarray']=np.core.multiarray
    sys.modules['numpy._core.numeric']=np.core.numeric
for p in sys.argv[sys.argv.index('--')+1:]:
    t=time.time();d=pickle.load(open(p,'rb'));bpy.ops.wm.read_factory_settings(use_empty=True)
    def ob(n,V,F):
        me=bpy.data.meshes.new(n);me.from_pydata([(a,-c,b) for a,b,c in np.asarray(V).tolist()],[],[list(f) for f in F]);o=bpy.data.objects.new(n,me);bpy.context.collection.objects.link(o);return o
    b=ob('body',d['B'],d['BF']);s=ob('shoes',d['SV'],d['SF'])
    u=[]
    if d.get('under') and __import__('os').path.exists(d['under']+'.npy'):
        U=pickle.load(open(d['under']+'.g','rb'));u=[ob('under',np.load(d['under']+'.npy'),U['F2'])]
    for o in(b,s,*u):
        o.modifiers.new('c','COLLISION');o.collision.thickness_outer=.002;o.collision.thickness_inner=.02;o.collision.cloth_friction=12 if o is b else 6
    Y=np.asarray(d['Y']);c=ob('cloth',Y,d['F'])
    # the cut: the same piece, wider and longer
    c.shape_key_add(name='Basis');k=c.shape_key_add(name='cut');mid=Y.mean(0)
    R=(Y-mid)*[d['wide'],d['long'],d['wide']]+mid;k.data.foreach_set('co',np.stack([R[:,0],-R[:,2],R[:,1]],1).ravel());k.value=0
    g=c.vertex_groups.new(name='pin');top=Y[:,1].max()
    pin=np.clip((Y[:,1]-(top-.05))/.02,0,1) if d['legs'] or d['skirt'] else np.clip((Y[:,1]-(top-.045))/.03,0,1)*.9
    if 'shirt' in p:pin=np.maximum(pin,(np.abs(Y[:,2])<.016)*(Y[:,0]>0)*.97)   # buttoned
    for i in np.flatnonzero(pin>0):g.add([int(i)],float(pin[i]),'REPLACE')
    m=c.modifiers.new('cl','CLOTH');q=m.settings;st=d['st'];q.quality=8;q.mass=.25;q.tension_stiffness=q.compression_stiffness=25;q.shear_stiffness=8;q.bending_stiffness=.12*st;q.tension_damping=q.compression_damping=8;q.bending_damping=.6;q.air_damping=1.5
    q.vertex_group_mass='pin';q.rest_shape_key=k;q.pin_stiffness=1
    x=m.collision_settings;x.use_collision=True;x.distance_min=.002;x.collision_quality=3;x.use_self_collision=True;x.self_distance_min=.0015;x.self_friction=5
    sc=bpy.context.scene;sc.frame_start=1;sc.frame_end=52;m.point_cache.frame_end=52
    for f in range(1,53):sc.frame_set(f)
    e=c.evaluated_get(bpy.context.evaluated_depsgraph_get());o=np.empty(len(e.data.vertices)*3);e.data.vertices.foreach_get('co',o);o=o.reshape(-1,3);o=np.stack([o[:,0],o[:,2],-o[:,1]],1)
    np.save(p[:-3]+'.npy',o);print('DRAPED',p,len(o),'moved %.3f'%np.abs(o-Y).max(),'%.0f s'%(time.time()-t),flush=True)
