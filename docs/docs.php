<?php

namespace App\Docs;

use Illuminate\Support\Facades\Route;
use Illuminate\Support\Facades\File;

class Docs
{
    public static function routes()
    {
        Route::get('/docs/{path?}', function ($path = null) {
            $filePath = resource_path('docs/' . ($path ?? 'index') . '.md');

            if (!File::exists($filePath)) {
                abort(404);
            }

            $content = File::get($filePath);

            return view('docs', ['content' => $content]);
        })->where('path', '.*');
    }

    public static function getDocs($path = null)
    {
        $filePath = resource_path('docs/' . ($path ?? 'index') . '.md');

        if (!File::exists($filePath)) {
            abort(404);
        }

        dd($filePath);

        return File::get($filePath);
    }

    public static function getAllDocs()
    {
        $docsPath = resource_path('docs');
        $files = File::allFiles($docsPath);
        $docs = [];

        foreach ($files as $file) {
            $relativePath = str_replace($docsPath . DIRECTORY_SEPARATOR, '', $file->getPathname());
            $docs[] = str_replace('.md', '', $relativePath);
        }

        return $docs;
    }
}